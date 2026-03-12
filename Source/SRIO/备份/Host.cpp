#include "SRIO.h"
#include "../MicroDelay/MicroTimer.h"

#include<vector>
#include<regex>
#include<fstream>
#include<string>

#ifdef _WIN64
#pragma comment(lib,"..\\..\\Library\\wtapi_lowlevel\\Win64\\wtapi_lowlevel64.lib")
#else
#pragma comment(lib,"..\\..\\Library\\wtapi_lowlevel\\Win32\\wtapi_lowlevel.lib")
#endif

UINT32 Wtdriver_Ext_FindDevice(UINT16 VendorID, UINT16 DeviceID, UINT8 Rev, UINT32 devInst)
{
	UINT32 devNum = 0;
	PCI_CONFIG_HEADER_0 sPCIConfig;

	for (UINT32 uiDevice = 0; uiDevice < 8; uiDevice++)
	{
		if (Wtdriver_Open(uiDevice) == 0) // 打开成功
		{
			Wtdriver_Read_PciConfig(uiDevice, &sPCIConfig);
			if ((sPCIConfig.VendorID == VendorID) && (sPCIConfig.DeviceID == DeviceID) && (sPCIConfig.RevisionID == Rev)){
				if (devNum == devInst)
					return uiDevice;
				devNum++;
			}
		}
	}

	return (UINT32)(-1);
}

BOOL Is64bitSystem()
{
	SYSTEM_INFO inf;
	GetNativeSystemInfo(&inf);
	if ((inf.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64) ||
		(inf.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_IA64))
		return TRUE;
	else
		return FALSE;
}

SRIO * SRIO::SrioHandle[SRIO_MAX_DEV][SRIO_MAX_CH] = {
	{NULL, NULL, NULL, NULL},
	{NULL, NULL, NULL, NULL},
	{NULL, NULL, NULL, NULL},
	{NULL, NULL, NULL, NULL},
	{NULL, NULL, NULL, NULL},
	{NULL, NULL, NULL, NULL},
	{NULL, NULL, NULL, NULL},
	{NULL, NULL, NULL, NULL}
};

int __stdcall InterruptThreadMain(UINT nDevice)
{
	for (UINT32 i = 0; i < SRIO_MAX_DEV; i++) {
		for (UINT32 j = 0; j < SRIO_MAX_CH; j++) {
			//if ((SRIO::SrioHandle[i][j] != NULL) && (SRIO::SrioHandle[i][j]->GetLowlevelHandle() == nDevice)) {
			//	// 中断处理
			//}
		}
	}
	return 0;
}

SRIO::SRIO():srcTid(0)
{
	this->magic = SRIO_CONST_MAGIC;

	this->devInst = 0;
	this->chInst = 0;

	this->rxdma.valid = FALSE;
	this->rxdma.len = 0;
	this->rxdma.curOff = 0;
	this->rxdma.usrAddr = NULL;
	this->rxdma.phyAddr.QuadPart = 0;
	InitializeCriticalSection(&this->rxdma.cs);

	this->txdma.valid = FALSE;
	this->txdma.len = 0;
	this->txdma.curOff = 0;
	this->txdma.usrAddr = NULL;
	this->txdma.phyAddr.QuadPart = 0;
	InitializeCriticalSection(&this->txdma.cs);

	this->threadFlag = true;
}

SRIO::~SRIO()
{
	// 结束接收线程
	this->threadFlag = false;
	if (this->rxData.joinable()) {
		this->rxData.join();
	}
	if (this->rxMesg.joinable()) {
		this->rxMesg.join();
	}
}

BOOL  SRIO::HandleCheck(HANDLE hdev) {
	try {
		if (hdev == nullptr)
			return false;
		if (((SRIO *)hdev)->magic != SRIO_CONST_MAGIC) {
			return false;
		}
		return true;
	}
	catch (const std::exception&) {
		return false;
	}
}

INT32 SRIO::FirmwareUpdate(UINT32 instance, const wchar_t *fileName, volatile UINT32 *pProgress)
{
	UINT32 uiDevice = Wtdriver_Ext_FindDevice(SRIO_VEN_ID, SRIO_DEV_ID, SRIO_REV_ID, instance);
	if (uiDevice > SRIO_MAX_DEV) {
		return SRIO_ERR_DEV_OPEN;
	}

	PUINT32 bar0 = (PUINT32)Wtdriver_GetMapAddress(uiDevice, 0);
	if (bar0 == nullptr) {
		return SRIO_ERR_DEV_OPEN;
	}
	
	QSPI flash(&bar0[PCIE_BASE_FLASH >> 2]);

	*pProgress = 0;
	INT32 status = 0;
	UINT32 fileLen = 0;
	UINT32 sigLen = 0;
	FILE *fp = NULL;

	const UINT32 blockLen = 0x1000; // 单次读写长度
	errno_t err = _wfopen_s(&fp, fileName, L"rb");
	if ((err != 0) || (fp == NULL)) {
		return SRIO_ERR_FILE_OPEN;
	}

	fseek(fp, 0, SEEK_END);
	fileLen = ftell(fp);
	if ((fileLen == 0) || (fileLen > 0x1000000)) {
		fclose(fp);
		return SRIO_ERR_FILE_LENGTH;
	}

	fseek(fp, 0, SEEK_SET);
	PUINT8 fbuf = (PUINT8)malloc(fileLen);
	if (NULL == fbuf) {
		fclose(fp);
		return SRIO_ERR_MALLOC;
	}
	fread_s(fbuf, fileLen, sizeof(char), fileLen, fp);

	if (!flash.Init()) {
		goto release_resources;
	}

	Sleep(2);

	if (!flash.QuadMode(true)) {
		goto release_resources;
	}

	Sleep(2);

	// Erase
	for (UINT32 i = 0; i <= ((fileLen - 1) | 0xFFFF); ) {
		if (!flash.BlockErase(i)) {
			goto release_resources;
		}
		i = i + 0x10000;
		*pProgress = (((UINT64)i) * 10000) / ((fileLen - 1) | 0xFFFF);
	}
	*pProgress = 10000;

	// Write 每次写4KB长度
	sigLen = 0;
	for (UINT32 i = 0; i < fileLen; ) {
		if ((fileLen - i) < blockLen)
			sigLen = fileLen - i;
		else
			sigLen = blockLen;

		if (!flash.QuadWrite(i, &sigLen, &fbuf[i])) {
			goto release_resources;
		}
		i = i + sigLen;
		*pProgress = ((((UINT64)i) * 10000) / fileLen) + 10000;
	}
	*pProgress = 20000;

	Sleep(2);

	// 回读验证阶段
	sigLen = 0;
	UINT8 readBuf[blockLen];
	for (UINT32 i = 0; i < fileLen; ) {
		if ((fileLen - i) < blockLen)
			sigLen = fileLen - i;
		else
			sigLen = blockLen;

		if (!flash.QuadRead(i, &sigLen, readBuf)) {
			goto release_resources;
		}

		if (memcmp(&fbuf[i], readBuf, sigLen) != 0) {
			status = SRIO_ERR_VERI_FAILED;
			goto release_resources;
		}

		i = i + sigLen;
		*pProgress = ((((UINT64)i) * 10000) / fileLen) + 20000;
	}
	*pProgress = 30000;

release_resources:
	free(fbuf);
	fclose(fp);

	return status;
}

INT32 SRIO::OpenChannel(UINT32 devNum, UINT32 chNum, HANDLE &hDev)
{
	BOOL   bStatus = TRUE;
	INT32  status = 0;

	SRIO  *pSrioDev = NULL;

	if ((devNum >= SRIO_MAX_DEV) || (chNum >= SRIO_MAX_CH)) {
		return  SRIO_ERR_PARAM;
	}

	/**********************************************************************************************************************/
	// 检查设备是否已经打开
	if ((SRIO::SrioHandle[devNum][chNum] != NULL) &&
		(SRIO::SrioHandle[devNum][chNum]->devInst== devNum) &&
		(SRIO::SrioHandle[devNum][chNum]->chInst == chNum)) {
		hDev = SRIO::SrioHandle[devNum][chNum];
		return SRIO_API_SUCCESS;
	}

	/**********************************************************************************************************************/
	// 创建通道对象
	pSrioDev = new(std::nothrow) SRIO();
	if (pSrioDev == NULL) {
		return SRIO_ERR_MALLOC;
	}

	pSrioDev->devInst = devNum;
	pSrioDev->chInst = chNum;

	/**********************************************************************************************************************/
	// 打开设备

	pSrioDev->uiDevice = Wtdriver_Ext_FindDevice(SRIO_VEN_ID, SRIO_DEV_ID, SRIO_REV_ID, devNum);
	if (pSrioDev->uiDevice == (UINT32)(-1)) {
		status = SRIO_ERR_DEV_OPEN;
		goto EXIT_FUNCTION;
	}

	/**********************************************************************************************************************/
	// 检查设备硬件ID

	if (Wtdriver_Open(pSrioDev->uiDevice) != 0) {
		status = SRIO_ERR_DEV_OPEN;
		goto EXIT_FUNCTION;
	}

	Wtdriver_Read_PciConfig(pSrioDev->uiDevice, &pSrioDev->pciCfg);

	pSrioDev->bar0 = (PUINT32)Wtdriver_GetMapAddress(pSrioDev->uiDevice, 0);
	if (pSrioDev->bar0 == NULL) {
		status = SRIO_ERR_BAR_MAP;
		goto EXIT_FUNCTION;
	}

	pSrioDev->chReg = &pSrioDev->bar0[CTRL_SECTION(pSrioDev->chInst, 0) >> 2];
	pSrioDev->chCnt = pSrioDev->ReadChannelReg(SRIO_CHANNEL_COUNT);
	pSrioDev->flash.SetBaseAddress(&pSrioDev->bar0[PCIE_BASE_FLASH >> 2]);
	pSrioDev->cdcm.SetBaseAddress(&pSrioDev->bar0[PCIE_BASE_CDCM >> 2]);
	pSrioDev->xadc.SetBaseAddress(&pSrioDev->bar0[PCIE_BASE_XADC >> 2]);
	pSrioDev->eeprom.SetBaseAddress(&pSrioDev->bar0[PCIE_BASE_EEPROM >> 2]);
	pSrioDev->qsfp[0].Init(&pSrioDev->bar0[PCIE_BASE_IIC0 >> 2]);
	pSrioDev->qsfp[1].Init(&pSrioDev->bar0[PCIE_BASE_IIC1 >> 2]);

#ifdef _DEBUG
	pSrioDev->chCnt = 2;
#endif // _DEBUG

	if ((pSrioDev->chCnt > SRIO_MAX_CH) || (pSrioDev->chCnt == 0)) {
		status = SRIO_ERR_CH_CNT;
		goto EXIT_FUNCTION;
	}

	if (pSrioDev->chCnt <= pSrioDev->chInst) {
		status = SRIO_ERR_CH_CNT;
		goto EXIT_FUNCTION;
	}
	/**********************************************************************************************************************/
	// 寄存器操作

	// 逻辑复位，只复位逻辑，不复位SRIO IP核
	pSrioDev->WriteChannelReg(SRIO_CH_RESET_OFFSET, 0x00000002U);
	Sleep(100);
	pSrioDev->WriteChannelReg(SRIO_CH_RESET_OFFSET, 0x00000000U);

	/**********************************************************************************************************************/
	// 中断线程创建

	// 关闭通道中断
	pSrioDev->WriteChannelReg(SRIO_INT_EN_OFFSET, 0x00000000U);

	// 创建EVENT对象
	Wtdriver_IrqDisable(pSrioDev->uiDevice);
	Wtdriver_CreateEvent(pSrioDev->uiDevice);

	Wtdriver_SetUserHandle(pSrioDev->uiDevice, InterruptThreadMain);

	Wtdriver_IrqEnable(pSrioDev->uiDevice);
	
	// 打开通道中断
	pSrioDev->WriteChannelReg(SRIO_INT_EN_OFFSET, 0x3FF);

	/**********************************************************************************************************************/
	// DMA缓存空间获取

	if (Wtdriver_Malloc_DMA_Length(pSrioDev->uiDevice, SRIO_DMA_SIZE * pSrioDev->chCnt, 64) != 0) {
		status = SRIO_ERR_DMA_FAIL;
		goto EXIT_FUNCTION;
	}

	{
		ULARGE_INTEGER phy;
		phy.QuadPart = Wtdriver_GetPhyAddress(pSrioDev->uiDevice);

		PUINT32 usr = (PUINT32)Wtdriver_GetDMAMemoryAddress(pSrioDev->uiDevice);
		if (!Is64bitSystem()) {
			phy.HighPart = 0;
		}
		pSrioDev->txdma.phyAddr.QuadPart = phy.QuadPart + (SRIO_DMA_SIZE * pSrioDev->chInst);
		pSrioDev->txdma.usrAddr = &usr[(SRIO_DMA_SIZE * pSrioDev->chInst) >> 2];
		pSrioDev->txdma.curOff = 0;
		pSrioDev->txdma.len = SRIO_TX_DMA_SIZE;
		pSrioDev->txdma.valid = TRUE;

		pSrioDev->WriteReg(PCIE_AXIBAR_U(0), pSrioDev->txdma.phyAddr.HighPart);
		pSrioDev->WriteChannelReg(TX_DMA_START_ADDR, pSrioDev->txdma.phyAddr.LowPart);
		pSrioDev->WriteChannelReg(TX_DMA_BLOCK_NUM, pSrioDev->txdma.len >> 9);
		pSrioDev->WriteChannelReg(TX_DMA_EN, 1);


		pSrioDev->rxdma.phyAddr.QuadPart = phy.QuadPart + (SRIO_DMA_SIZE * pSrioDev->chInst) + SRIO_TX_DMA_SIZE;
		pSrioDev->rxdma.usrAddr = &usr[((SRIO_DMA_SIZE * pSrioDev->chInst) + SRIO_TX_DMA_SIZE) >> 2];
		pSrioDev->rxdma.curOff = 0;
		pSrioDev->rxdma.len = SRIO_RX_DMA_SIZE;
		pSrioDev->rxdma.valid = TRUE;

		pSrioDev->WriteChannelReg(RX_DMA_START_ADDR, pSrioDev->rxdma.phyAddr.LowPart);
		pSrioDev->WriteChannelReg(RX_DMA_BLOCK_NUM, SRIO_RX_DMA_SIZE>>9);
		pSrioDev->WriteChannelReg(RX_DMA_EN, 1);
	}

	///////////////////////////////////////////////////////////////////////////////////
	SRIO::SrioHandle[pSrioDev->devInst][pSrioDev->chInst] = pSrioDev;

	///////////////////////////////////////////////////////////////////////////////////
	// 给硬件配置系统时间
	{
		UINT32 yymmdd = 0;
		UINT32 hhmmss = 0;
		SYSTEMTIME st;
		GetLocalTime(&st);

		hhmmss |= HEX2BCD(st.wHour) << 16;
		hhmmss |= HEX2BCD(st.wMinute) << 8;
		hhmmss |= HEX2BCD(st.wSecond);
		//pSrioDev->WriteChannelReg(SRIO_TIME_HHMMSS, hhmmss);

		yymmdd |= HEX2BCD(st.wYear) << 16;
		yymmdd |= HEX2BCD(st.wMonth) << 8;
		yymmdd |= HEX2BCD(st.wDay);
		//pSrioDev->WriteChannelReg(SRIO_TIME_YYMMDD, yymmdd);
	}
	///////////////////////////////////////////////////////////////////////////////////
	pSrioDev->WriteChannelReg(MON_ENABLE, MON_ENABLE_TARGET | MON_ENABLE_INITIATOR);

	hDev = pSrioDev;
	return SRIO_API_SUCCESS;

EXIT_FUNCTION:

	if (pSrioDev) {
		delete pSrioDev;
	}

	return status;
}

UINT32  SRIO::SendPacket(PSRIO_TX_PKT array, UINT32 numPkt)
{
	EnterCriticalSection(&this->txdma.cs);

	UINT32 cr = this->ReadChannelReg(TX_DMA_CR) << 9;
	UINT32 wcnt = 0;
	UINT64 timer = 0;
	while (wcnt < numPkt) {
		
		if ((((this->txdma.curOff + 0x200) % this->txdma.len) == cr)) { //DMA 满

			if (MicroTimer::TimerCheck(timer)) {
				LeaveCriticalSection(&this->txdma.cs);
				return wcnt;
			}

			this->WriteChannelReg(TX_DMA_CW, this->txdma.curOff >> 9);
			MicroTimer::MicroDelay(100);
			cr = this->ReadChannelReg(TX_DMA_CR) << 9;
			continue;
		}

		timer = MicroTimer::TimerSet(1000000);

		memcpy(&this->txdma.usrAddr[this->txdma.curOff >> 2], &array[wcnt], sizeof(SRIO_TX_PKT));
		wcnt++;
		this->txdma.curOff += 0x200;
		if (this->txdma.curOff >= this->txdma.len)
			this->txdma.curOff = 0;
	}

	this->WriteChannelReg(TX_DMA_CW, this->txdma.curOff >> 9);

	LeaveCriticalSection(&this->txdma.cs);

	return wcnt;
}

UINT32  SRIO::RecvPacket(PSRIO_TX_PKT array, UINT32 numPkt)
{
	EnterCriticalSection(&this->rxdma.cs);

	UINT32 cw = this->ReadChannelReg(RX_DMA_CW) << 9;
	UINT32 rcnt = 0;
	while ((this->rxdma.curOff != cw) && (rcnt < numPkt)) {
		memcpy(&array[rcnt], &this->rxdma.usrAddr[this->rxdma.curOff >> 2], sizeof(SRIO_TX_PKT));
		rcnt++;
		this->rxdma.curOff += 0x200;
		if (this->rxdma.curOff >= this->rxdma.len)
			this->rxdma.curOff = 0;
	}

	this->WriteChannelReg( RX_DMA_CR , this->rxdma.curOff >> 9);

	LeaveCriticalSection(&this->rxdma.cs);
	return rcnt;
}

#ifdef _DEBUG
#include<iostream>
#include<iomanip>
#endif
BOOL   SRIO::CdcmClockSet(const char * filename)
{
	std::string str;
	std::ifstream cfg(filename);
	if (!cfg.is_open()) {
		return false;
	}

	UINT32 index, value;
	std::smatch mch;

	this->CdcmReset();
	while (std::getline(cfg, str)){
		if (std::regex_match(str, mch, std::regex("^Register[ ]+([0-9]+)[ ]*:[ ]*([0-9a-fA-F]+)[ ]*$"))) {
			index = std::strtoul(mch[1].str().c_str(), nullptr, 10);
			value = std::strtoul(mch[2].str().c_str(), nullptr, 16);

			if ((index == 21) || (index == 40)) // 只读寄存器不写
				continue;
#ifdef _DEBUG
			std::cout <<"index " << std::dec << std::setw(2) << std::setfill('0') << index
				<< " ;value " << std::hex << std::setw(4) << std::setfill('0') << value << std::endl;
#endif
			this->WriteCdcmReg(index, value);
		}
	}
	

	cfg.close();

	UINT64 timer = MicroTimer::TimerSet(100000);
	while (true){
		if (!(this->ReadCdcmReg(21) & 4)) {
			break;
		}
		if (MicroTimer::TimerCheck(timer)) {
#ifdef _DEBUG
			std::cout << "Clock unlock error!" << std::endl;
#endif
			this->CdcmUnreset();
			return false;
		}
		MicroTimer::MicroDelay(1000);
	}
#ifdef _DEBUG
	std::cout << "Clock set success!" << std::endl;
#endif
	this->CdcmUnreset();

	return true;
}


void SRIO::RxDataThread()
{
	while (this->threadFlag){
		UINT32 cw = this->ReadChannelReg(RX_DMA_CW) << 9;
		UINT32 rcnt = 0;
		while ((this->rxdma.curOff != cw)) {
			if (!rxbuf.TryPush((SRIO_RX_PKT*)&this->rxdma.usrAddr[this->rxdma.curOff >> 2], 1))
				break; // rxbuf满
			rcnt++;
			this->rxdma.curOff += 0x200;
			if (this->rxdma.curOff >= this->rxdma.len)
				this->rxdma.curOff = 0;
		}

		this->WriteChannelReg(RX_DMA_CR, this->rxdma.curOff >> 9);

		if (rcnt == 0) {
			MicroTimer::MicroDelay(2000);
		}
	}
}

void SRIO::RxMesgThread()
{
	SRIO_RX_PKT rpkt;
	while (this->threadFlag) {

		// 从缓冲器中读取1包
		if (!rxbuf.ReadAndPop(&rpkt, 1)) { // 读取失败
			MicroTimer::MicroDelay(1000);
			continue;
		}

		if ((rpkt.dir == 0)&&(rpkt.hd.com.ftype == FTYPE_RESP)) { // IRESP 
			switch (rpkt.hd.com.ftype)
			{
			default:
				break;
			}
		}

	}
}
