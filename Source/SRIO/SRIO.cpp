#include "SRIO.h"
#include "../MicroDelay/MicroTimer.h"
#include<iostream>
#include<vector>
#include<regex>
#include<fstream>
#include<string>
#include<sstream>
#include<cstdint>

#ifdef _WIN64
#pragma comment(lib,"..\\..\\Library\\wtapi_lowlevel\\Win64\\wtapi_lowlevel64.lib")
#else
#pragma comment(lib,"..\\..\\Library\\wtapi_lowlevel\\Win32\\wtapi_lowlevel.lib")
#endif
static int second_part = 0;
SRIO *global[2];

bool timeout_flag = false;
UINT8 bufferA[1024 * 1024] = { 0 };
SRIO_RX_TIMETAG time_tag[1000];
int	global_ch = 0;
int global_dev = 0;
PUINT32 global_bar0 = NULL;
bool	bwtestflag = false;
bool	txdelay_test = false;
bool	rxdelay_test = false;
int		NRead_Len = 0;
HANDLE	data_arrived_event;
UINT32	interval = 0;
UINT32	reg_txtag[3] = { 0 };
UINT32	reg_rxtag[3] = { 0 };
UINT32	txtime_index = 0;
UINT32	rxtime_index = 0;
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

bool fileExists(const char* filename)
{
	FILE* file = fopen(filename, "r");
	if (file)
	{
		fclose(file);
		return true;
	}
	return false;
}
//通道异常复位后的处理
int __stdcall Ch_Reinit()
{
	//DMA
	//使能
	//数据处理
	//一些标识复位
	return 0;
}

int __stdcall InterruptThreadMain(UINT nDevice)
{
	for (size_t i = 0; i < 4; i++){
		SRIO * srio = SRIO::SrioHandle[nDevice][i];
		if (!srio) {
			continue;
		}	
		//清中断
		srio->Irq_Status = srio->ReadReg(CH_IRQ_STATUS);
		srio->WriteReg(CH_IRQ_CLR, srio->Irq_Status);

		if ((srio->Irq_Status & 0x01) && (srio->cur_ch == 0))	//ch0 DMA
		{
			srio->irq_dma.store(true, std::memory_order_release);
			srio->RxDataInterrupt();
		}
		if ((srio->Irq_Status & 0x02) && (srio->cur_ch == 0))	//ch0 Doorbell
		{
			global_ch = 0;
			srio->irq_doorbell.store(true, std::memory_order_release);
			srio->DbInterrupt(global_ch);
		}
		if ((srio->Irq_Status & 0x04) && (srio->cur_ch == 0))	//ch0 Nread
		{
			global_ch = 0;
			srio->irq_nread.store(true, std::memory_order_release);
			srio->NrInterrupt(global_ch);
		}
		if ((srio->Irq_Status & 0x08) && (srio->cur_ch == 1))	//ch1 DMA
		{
			global_ch = 1;
			srio->irq_dma.store(true, std::memory_order_release);
			srio->RxDataInterrupt();
		}
		if ((srio->Irq_Status & 0x10) && (srio->cur_ch == 1))	//ch1 Doorbell
		{
			global_ch = 1;
			srio->irq_doorbell.store(true, std::memory_order_release);
			srio->DbInterrupt(global_ch);
		}
		if ((srio->Irq_Status & 0x20) && (srio->cur_ch == 1))	//ch1 Nread
		{
			global_ch = 1;
			srio->irq_nread.store(true, std::memory_order_release);
			srio->NrInterrupt(global_ch);
		}
	}
	
	return 0;
}

SRIO::SRIO()
{
	this->magic = SRIO_CONST_MAGIC;

	this->devInst = 0;
	this->chInst = 0;
	this->uiDevice = 0;
	this->chCnt = 0;

	this->bar0 = nullptr;
	this->chReg = nullptr;

	this->rxdma.valid = FALSE;
	this->rxdma.len = 0;
	this->rxdma.curOff = 0;
	this->rxdma.usrAddr = NULL;
	this->rxdma.phyAddr.QuadPart = 0;
	InitializeCriticalSection(&this->rxdma.cs);

	this->initiator_dma.valid = FALSE;
	this->initiator_dma.len = 0;
	this->initiator_dma.curOff = 0;
	this->initiator_dma.usrAddr = NULL;
	this->initiator_dma.phyAddr.QuadPart = 0;
	InitializeCriticalSection(&this->initiator_dma.cs);

	this->target_dma.valid = FALSE;
	this->target_dma.len = 0;
	this->target_dma.curOff = 0;
	this->target_dma.usrAddr = NULL;
	this->target_dma.phyAddr.QuadPart = 0;
	InitializeCriticalSection(&this->target_dma.cs);

	this->threadFlag = false;
	//////////////////////////////////////////////////////////////////////////
	// HOST 参数初始化

#ifdef _NREAD_TIME_DEBUG_
	memset(tset, 0, NREAD_TIME_TAG_CNT * 10);
#endif // _NREAD_TIME_DEBUG_

	// IO 功能
	srcTid = 0;
	for (size_t i = 0; i < 256; i++){
		tidUse[i] = false;
		tidSts[i] = false;
		memset(&respPkt[i], 0, sizeof(SRIO_RX_PKT));
	}

	// 消息功能
	for (size_t i = 0; i < 256; i++) {
		msgtag[i] = false;
		msgerr[i] = false;
	}

	//////////////////////////////////////////////////////////////////////////////
	// Agent 参数初始化

	// 消息组包资源
	for (size_t i = 0; i < 256; i++)
	{
		this->msgRcUse[i] = false;
		this->msgRcTimer[i] = 0;
		this->segBitMask[i] = 0;
		this->index2Key[i] = 0;
		memset(this->msgpkt[i], 0, 16 * sizeof(SRIO_RX_PKT));
	}
	this->iterRc = 0;

	// 数据流组包资源
	for (size_t i = 0; i < 256; i++){
		this->dsRcUse[i] = false;
		this->dsRcTimer[i] = 0;
		this->dsIndex2Key[i] = 0;
		this->dsOffset[i] = 0;
		memset(&dsInfo[i], 0, sizeof(SRIO_DS_INFO));
		memset(dsData[i], 0, 0x10000);
	}
	this->dsIterRc = 0;

	// 回调与统计
	this->dbCall = nullptr;
	this->ioCall = nullptr;
	 this->mgCall = nullptr;
	 this->dsCall = nullptr;
	 this->Nr_Cur_Tid = 0;
	 ///////////////////////////////////////////////////////////////////
	 // 监控
	 monflag = false;
	 MonRecvCnt = 0;
	 MonDropCnt = 0;
	 this->seqnumTX = 0;
	 this->seqnumRX = 0;
	 ireqByteCnt = 0;
	 irespByteCnt = 0;
	 treqByteCnt = 0;
	 trespByteCnt = 0;
}

SRIO::~SRIO()
{
	if (this->chReg != nullptr) {
		
	}
#ifdef _PRINT_DMA_DATA_
	if (this->TXDmaFile.is_open())
	{
		this->TXDmaFile.close();
	}
	if (this->RXDmaFile.is_open())
	{
		this->RXDmaFile.close();
	}
#endif // _PRINT_DMA_DATA_
	// 结束接收线程
	this->threadFlag = false;
	this->monflag = false;
	if (this->rxData.joinable()) {
		this->rxData.join();
	}
	if (this->rxMesg.joinable()) {
		this->rxMesg.join();
	}
	if (this->dbThread.joinable()) {
		this->dbThread.join();
	}
	if (this->ioThread.joinable()) {
		this->ioThread.join();
	}
	if (this->mgThread.joinable()) {
		this->mgThread.join();
	}
	if (this->dsThread.joinable()) {
		this->dsThread.join();
	}
	if (this->monThread.joinable()) {
		this->monThread.join();
	}
	if (this->update_dataAddr.joinable()) {
		this->update_dataAddr.join();
	}
	
	printf("totalRecvByteCnt:0x%x,totalPacketCnt:0x%x\n", this->totalRecvByteCnt, this->totalRecvCnt);
	printf("totalInLineByteCnt:0x%x,totalOutLineByteCnt:0x%x\n",this->totalInLineByteCnt, this->totalOutLineByteCnt);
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

UINT32 SRIO::DeviceEnum(PSRIO_DEVINFO pDevInfo)
{
	UINT32 devNum = 0;
	PCI_CONFIG_HEADER_0 sPCIConfig;

	for (UINT32 uiDevice = 0; uiDevice < 8; uiDevice++){
		if (Wtdriver_Open(uiDevice) == 0) { // 打开成功
			Wtdriver_Read_PciConfig(uiDevice, &sPCIConfig);
			if ((sPCIConfig.VendorID == SRIO_VEN_ID) && 
				(sPCIConfig.DeviceID == SRIO_DEV_ID) && 
				(sPCIConfig.RevisionID == SRIO_REV_ID)) {
				if (pDevInfo != nullptr) {
					PUINT32 bar = (PUINT32)Wtdriver_GetMapAddress(uiDevice, 0);
					if (bar) {
						pDevInfo[devNum].typeCode = bar[WTCD >> 2];
						pDevInfo[devNum].chNum = bar[SRIO_CHANNEL_NUM >> 2];
					}
				}
				devNum++;
			}
		}
		else {
			break;
		}
	}
	global_dev = devNum;
	return devNum;
}

void SRIO::SRIODMA_Init(SRIO *pSrioDev, UINT32 chNum)
{
	ULARGE_INTEGER phy;
	phy.QuadPart = Wtdriver_GetPhyAddress(pSrioDev->uiDevice);

	PUINT32 usr = (PUINT32)Wtdriver_GetDMAMemoryAddress(pSrioDev->uiDevice);
	if (!Is64bitSystem()) {
		phy.HighPart = 0;
	}
	//INITIATOR DMA 指针初始化
	pSrioDev->initiator_dma.phyAddr.QuadPart = phy.QuadPart + (SRIO_DMA_SIZE * chNum);
	pSrioDev->initiator_dma.usrAddr = &usr[(SRIO_DMA_SIZE * chNum) >> 2];;
	pSrioDev->initiator_dma.len = SRIO_INITIATOR_DMA_SIZE;
	pSrioDev->initiator_dma.valid = TRUE;
	memset(pSrioDev->initiator_dma.usrAddr, 0, pSrioDev->initiator_dma.len);
	pSrioDev->WriteChannelReg(DMA_DOWN_START_ADDR0_INITIATOR, pSrioDev->initiator_dma.phyAddr.LowPart);
	pSrioDev->WriteChannelReg(DMA_DOWN_SIZE0_INITIATOR, SRIO_INITIATOR_DMA_SIZE);
	pSrioDev->WriteChannelReg(DMA_DOWN_CW_OFFSET0_INITIATOR, 0);
	pSrioDev->initiator_dma.curOff = 0;
	printf("initiator_dma(0x%x)--size:0x%x,phy addr:0x%x,usr addr:%p\n", DMA_DOWN_START_ADDR0_INITIATOR, pSrioDev->initiator_dma.len, pSrioDev->initiator_dma.phyAddr.QuadPart, pSrioDev->initiator_dma.usrAddr);

	//TARGET DMA 指针初始化
	pSrioDev->target_dma.phyAddr.QuadPart = phy.QuadPart + (SRIO_DMA_SIZE * chNum) + SRIO_INITIATOR_DMA_SIZE;
	pSrioDev->target_dma.usrAddr = &usr[((SRIO_DMA_SIZE * chNum) + SRIO_INITIATOR_DMA_SIZE) >> 2];;
	pSrioDev->target_dma.len = SRIO_TARGET_DMA_SIZE;
	pSrioDev->target_dma.valid = TRUE;
	memset(pSrioDev->target_dma.usrAddr, 0, pSrioDev->target_dma.len);
	pSrioDev->WriteChannelReg(DMA_DOWN_START_ADDR1_TARGET, pSrioDev->target_dma.phyAddr.LowPart);
	pSrioDev->WriteChannelReg(DMA_DOWN_SIZE1_TARGET, SRIO_TARGET_DMA_SIZE);
	pSrioDev->WriteChannelReg(DMA_DOWN_CW_OFFSET1_TARGET, 0);
	pSrioDev->target_dma.curOff = 0;
	printf("target_dma(0x%x)--size:0x%x,phy addr:0x%x,usr addr:%p\n", DMA_DOWN_START_ADDR1_TARGET, pSrioDev->target_dma.len, pSrioDev->target_dma.phyAddr.QuadPart, pSrioDev->target_dma.usrAddr);

	//RX DMA 指针初始化
	pSrioDev->rxdma.phyAddr.QuadPart = pSrioDev->target_dma.phyAddr.QuadPart + SRIO_TARGET_DMA_SIZE;
	pSrioDev->rxdma.usrAddr = (PUINT32)((PUINT8)pSrioDev->target_dma.usrAddr + SRIO_TARGET_DMA_SIZE);
	pSrioDev->rxdma.len = SRIO_RX_DMA_SIZE;
	pSrioDev->rxdma.valid = TRUE;
	memset(pSrioDev->rxdma.usrAddr, 0, pSrioDev->target_dma.len);
	pSrioDev->WriteChannelReg(DMA_UP_START_ADDR, pSrioDev->rxdma.phyAddr.LowPart);
	pSrioDev->WriteChannelReg(DMA_UP_SIZE, SRIO_RX_DMA_SIZE);
	pSrioDev->WriteChannelReg(DMA_UP_CW_OFFSET, 0);
	pSrioDev->rxdma.curOff = 0;
	printf("rxdma(0x%x)--size:0x%x,phy addr:0x%x,usr addr:%p\n", DMA_UP_START_ADDR, pSrioDev->rxdma.len, pSrioDev->rxdma.phyAddr.QuadPart, pSrioDev->rxdma.usrAddr);

}

INT32 SRIO::OpenChannel(UINT32 devNum, UINT32 chNum, HANDLE &hDev)
{
	BOOL   bStatus = TRUE;
	INT32  status = 0;
	SRIO  *pSrioDev = NULL;
	bool   isOtherChannelOpen = false;
	unsigned int rate = 0;

	if ((devNum >= SRIO_MAX_DEV) || (chNum >= SRIO_MAX_CH)) {
		return  SRIO_ERR_PARAM;
	}
	//printf("sizeof SRIO_TX_INITIATOR_PKT:%d.sizeof SRIO_TX_TARGET_PKT:%d\n",sizeof(SRIO_TX_INITIATOR_PKT),sizeof(SRIO_TX_TARGET_PKT));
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
	pSrioDev->cur_ch = chNum;
	/**********************************************************************************************************************/
	// 系统互斥防止重复打开

	std::stringstream srioMutexName;
	std::stringstream cdcmMutexName;
	srioMutexName << "_wtcomdriver_srio_instance_" << devNum << "_SRIO_KU5P_" << chNum << "_";
	cdcmMutexName << "_wtcomdriver_srio_instance_" << devNum << "_SRIO_KU5P_CDCM_";
	std::unique_ptr<SysMutex> mtxtemp(SysMutex::create(srioMutexName.str().c_str()));
	if (mtxtemp == nullptr) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	}
	pSrioDev->mtxSys = std::move(mtxtemp);

	if (!pSrioDev->mtxSys->lock(0)) {
		status = SRIO_ERR_DEVBUSY;
		goto EXIT_FUNCTION;
	}

	pSrioDev->mtxCdcm = std::unique_ptr<SysMutex>(SysMutex::create(cdcmMutexName.str().c_str()));
	if (pSrioDev->mtxCdcm == nullptr) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	}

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
	global_bar0 = (PUINT32)Wtdriver_GetMapAddress(pSrioDev->uiDevice, 0);
	pSrioDev->chReg = &pSrioDev->bar0[CTRL_SECTION(pSrioDev->chInst) >> 2];
	pSrioDev->xadc.SetBaseAddress(&pSrioDev->bar0[PCIE_BASE_XADC >> 2]);
	pSrioDev->flash.SetBaseAddress(&pSrioDev->bar0[PCIE_BASE_FLASH >> 2]);
	pSrioDev->cdcm.SetBaseAddress(&pSrioDev->bar0[PCIE_BASE_CDCM >> 2]);
	// 配置CDCM之前通道内寄存器不可访问
	if (!pSrioDev->CdcmClockSetInit(cdcmDefault[0])) {
		status = SRIO_ERR_UNDEFINE;
		goto EXIT_FUNCTION;
	}

	if (chNum == 0)
	{
		pSrioDev->WriteReg(SRIO_RESET_IP0, 0xFFFFFFFF);
	}
	if (chNum == 1)
	{
		pSrioDev->WriteReg(SRIO_RESET_IP1, 0xFFFFFFFF);
	}

	pSrioDev->chCnt = pSrioDev->ReadReg(SRIO_CHANNEL_NUM);
	if ((pSrioDev->chCnt > SRIO_MAX_CH) || (pSrioDev->chCnt == 0)) {
		status = SRIO_ERR_CH_CNT;
		goto EXIT_FUNCTION;
	}

	if (pSrioDev->chCnt <= pSrioDev->chInst) {
		status = SRIO_ERR_CH_CNT;
		goto EXIT_FUNCTION;
	}

	// DMA缓存空间获取

	if (Wtdriver_Malloc_DMA_Length(pSrioDev->uiDevice, SRIO_DMA_SIZE * pSrioDev->chCnt, 32) != 0) {
		status = SRIO_ERR_DMA_FAIL;
		goto EXIT_FUNCTION;
	}
	//DMAInit
	SRIODMA_Init(pSrioDev, pSrioDev->chInst);
	///////////////////////////////////////////////////////////////////////////////////
	// 分配线程需要的空间及创建线程
	if (!pSrioDev->rxbuf.Init(SRIO_RX_BUF_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};
#if 0
	if (!pSrioDev->db.Init(SRIO_AG_DB_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};

	if (!pSrioDev->mont.Init(SRIO_MON_RING_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};
	if (!pSrioDev->monr.Init(SRIO_MON_RING_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};
	if (!pSrioDev->spect.Init(SRIO_AG_SPECT_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};

	if (!pSrioDev->io.Init(SRIO_AG_IO_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};
	if (!pSrioDev->db.Init(SRIO_AG_DB_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};

	if (!pSrioDev->mg.Init(SRIO_AG_MG_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};
	if (!pSrioDev->ds.Init(SRIO_AG_DS_SIZE)){
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};

	if (!pSrioDev->nr.Init(SRIO_MON_NR_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};
	if (!pSrioDev->nw.Init(SRIO_MON_NW_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};
	if (!pSrioDev->nwr.Init(SRIO_MON_NWR_SIZE)) {
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	};
#endif

	pSrioDev->threadFlag = true;

	try{
		pSrioDev->rxMesg = std::thread(&SRIO::RxMesgThread, pSrioDev);
		pSrioDev->update_dataAddr = std::thread(&SRIO::Update_dataAddrThread, pSrioDev);
		//pSrioDev->dbThread = std::thread(&SRIO::AgentDbThread, pSrioDev);
		//pSrioDev->ioThread = std::thread(&SRIO::AgentIoThread, pSrioDev);
		//pSrioDev->mgThread = std::thread(&SRIO::AgentMgThread, pSrioDev);
		//pSrioDev->dsThread = std::thread(&SRIO::AgentDsThread, pSrioDev);
		//pSrioDev->monThread = std::thread(&SRIO::MonitorThread, pSrioDev);
	}catch (...){
		status = SRIO_ERR_SYSTEM;
		goto EXIT_FUNCTION;
	}
	data_arrived_event = CreateEvent(NULL, FALSE, FALSE, NULL);
	SRIO::SrioHandle[pSrioDev->uiDevice][pSrioDev->chInst] = pSrioDev;
	global[chNum] = pSrioDev;
	// 创建EVENT对象
#ifdef _DATA_INTERRUPT_MODE_
	//Wtdriver_IrqDisable(pSrioDev->uiDevice);
	Wtdriver_CreateEvent(pSrioDev->uiDevice);
	// 打开通道中断
	pSrioDev->WriteReg(IRQ_EN, 0x1);
	pSrioDev->WriteReg(CH_IRQ_EN, 0xFF);
	Wtdriver_SetUserHandle(pSrioDev->uiDevice, InterruptThreadMain);
	Wtdriver_IrqEnable(pSrioDev->uiDevice);
#endif

#ifdef _PRINT_DMA_DATA_
	pSrioDev->TXDmaFile.open("TXDMADATA.bin", std::ios::out | std::ios::binary);
	if (pSrioDev->TXDmaFile.is_open()) {
		printf("dma file open success\n");
	}
	pSrioDev->RXDmaFile.open("RXDMADATA.bin", std::ios::out | std::ios::binary);
	if (pSrioDev->RXDmaFile.is_open()) {
		printf("dma file open success\n");
	}

#endif // _PRINT_DMA_DATA_
#ifdef _TIMETAG_CHECK_
	sprintf(filename, "Recv_time_tag_ch%d.csv", chNum);
	pSrioDev->RecvDataTimeTag.open(filename, std::ios::app);
	if (!pSrioDev->RecvDataTimeTag.is_open()) {
		printf("%s open failed\n", filename);
	}
	pSrioDev->RecvDataTimeTag << "TimeTag1" << "," << "TimeTag2" << "," << "TimeTag3" << "," << "差值" << std::endl;
#endif
	hDev = pSrioDev;
	return SRIO_API_SUCCESS;

EXIT_FUNCTION:

	if (pSrioDev) {
		delete pSrioDev;
	}

	return status;
}
#if 1
INT32  SRIO::Send_INITIATOR_Packet(PSRIO_TX_INITIATOR_PKT array, UINT32 numPkt,PUINT8 data, UINT32 data_len)
{
	int i = 0;
	UINT64 timer = 0;
	UINT32 wcnt = 0;
	UINT32 total_len = 0;
	UINT32 offset = 0;
	UINT32 buffer_tail = 0;
	UINT32 buffer_head = 0;
	UINT32 print_size = 0;
	UINT32 copy_len = 0;
	UINT32 temp_copy = 0;
	UINT32 remain_copy = 0;
	UINT32 data_offset = 0;
	PUINT8 tempptr = NULL;
	EnterCriticalSection(&this->initiator_dma.cs);
	UINT32 cr = this->ReadChannelReg(DMA_DOWN_CR_OFFSET0_INITIATOR);
	UINT32 free_buffer = 0;
	free_buffer = (this->initiator_dma.curOff >= cr) ? (this->initiator_dma.len - (this->initiator_dma.curOff-cr)-0x400) : (cr - this->initiator_dma.curOff-0x400);//还能写多少数据
	UINT32 require_buffer = numPkt*(array->data_len + 32);
	UINT32 header_size = this->passthrough ? sizeof(SRIO_TX_INITIATOR_PKT) : (sizeof(SRIO_TX_INITIATOR_PKT) - sizeof(SRIO_HEADER));
	//记录时间，只在第一次或是重置后更新
	if (initiator_dma_update == 0)
	{
		QueryPerformanceFrequency(&this->initiator_dma.freq);
		QueryPerformanceCounter(&this->initiator_dma.start_time);
	}

	timer = MicroTimer::TimerSet(1000000);
	while (wcnt < numPkt) 
	{
		if (free_buffer<require_buffer)
		{
			cr = this->ReadChannelReg(DMA_DOWN_CR_OFFSET0_INITIATOR);
			free_buffer = (this->initiator_dma.curOff >= cr) ? (this->initiator_dma.len - (this->initiator_dma.curOff - cr) - 0x400) : (cr - this->initiator_dma.curOff - 0x400);
			//printf("wait...DOWN_CW_OFFSET:%x,DOWN_CR_OFFSET:%x\n", this->initiator_dma.curOff, cr);
			if (MicroTimer::TimerCheck(timer)) {
				LeaveCriticalSection(&this->initiator_dma.cs);
				return SRIO_ERR_TX_FAIL;
			}
			MicroTimer::MicroDelay(100);
			continue;
		}
		if ((this->initiator_dma.curOff + (array->data_len + 32)) > this->initiator_dma.len)//超边界
		{
			if (this->passthrough)
			{
				copy_len = this->payload_len + 8 + 32;//多算一个hello头
			}
			else
			{
				copy_len = this->payload_len + 32;
			}
			//先拷贝DMA剩余空间
			buffer_tail = this->initiator_dma.len - this->initiator_dma.curOff;
			//printf("initiator_dma buffer_tail=%x\n", buffer_tail);
			if (buffer_tail != 0) //为0这种情况是刚好用完DMA空间，不用翻转拼接，直接拷贝数据即可
			{
				//memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], (PUINT8)array, buffer_tail);
				if (buffer_tail > header_size)
				{
					memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], (PUINT8)array, header_size);//包头
					this->initiator_dma.curOff += header_size;
					if (data != NULL && data_len != 0)
					{
						memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], (PUINT8)data, (buffer_tail - header_size));
						this->initiator_dma.curOff += (buffer_tail - header_size);
					}
				}
				else
				{
					memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], (PUINT8)array, buffer_tail);
					this->initiator_dma.curOff += buffer_tail;
				}
				//printf("initiator_dma buffer is full,so copy 0x%x bytes firstly\n", buffer_tail);
			}

			//再回到起始地址拷贝剩余数据
			buffer_head = (array->data_len + 32) - buffer_tail;
			//printf("initiator_dma buffer_head=%x\n", buffer_head);
			if (buffer_head != 0)
			{
				this->initiator_dma.curOff = 0;
				if (!(buffer_tail > header_size))
				{
					memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], (PUINT8)array, (header_size- buffer_tail));
					this->initiator_dma.curOff += (header_size - buffer_tail);
					if (data != NULL&&data_len != 0)
					{
						memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], (PUINT8)data, buffer_head-(header_size - buffer_tail));
						this->initiator_dma.curOff += (buffer_head - (header_size - buffer_tail));
					}

				}
				else
				{
					memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], (PUINT8)data+(buffer_tail - header_size), buffer_head);
					this->initiator_dma.curOff += buffer_head;
				}
				//printf("initiator_dma buffer is full,so copy 0x%x bytes secondly\n", buffer_head);
				total_len = buffer_head;	//(payload + hello header) + pkt header
			}
			else if (buffer_head == 0)	//刚好用完DMA整个空间，指针应该重新回到起点
			{
				this->initiator_dma.curOff = 0;
			}
			//偏移长度32字节对齐
			if (this->initiator_dma.curOff % 32)
				this->initiator_dma.curOff = (this->initiator_dma.curOff / 32 + 1) * 32;
			if (this->initiator_dma.curOff > this->initiator_dma.len)//超边界
				this->initiator_dma.curOff = 0;
		}
		else
		{
			if (this->passthrough)
			{
				copy_len = this->payload_len + 8 + 32;//多算一个hello头
			}
			else 
			{
				copy_len = this->payload_len + 32;
			}
			//memcpy(&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], array, copy_len);
			memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], (PUINT8)array, header_size);//包头
			this->initiator_dma.curOff += header_size;
			if (data != NULL&&data_len != 0)
			{
				memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], (PUINT8)data, (copy_len - header_size));
			}
			total_len = array->data_len + 32;	//(payload + hello header) + pkt header
			this->initiator_dma.curOff += (copy_len - header_size);
			if (this->initiator_dma.curOff % 32)
				this->initiator_dma.curOff = (this->initiator_dma.curOff / 32 + 1) * 32;
			if (this->initiator_dma.curOff >= this->initiator_dma.len)//超边界
				this->initiator_dma.curOff = 0;

		}
		wcnt++;

	}
	//更新下行地址前读一次时间戳
	if (txdelay_test)
	{
		reg_txtag[0] = this->ReadReg(TIME_TAG_0);
		reg_txtag[1] = this->ReadReg(TIME_TAG_1);
		reg_txtag[2] = this->ReadReg(TIME_TAG_2);
		txtime_index++;
		this->WriteChannelReg(DMA_DOWN_CW_OFFSET0_INITIATOR, this->initiator_dma.curOff);
	}
	this->initiator_dma_update += total_len;
	if (this->initiator_dma_update >= SHOLD_UPDTAE)
	{
		this->WriteChannelReg(DMA_DOWN_CW_OFFSET0_INITIATOR, this->initiator_dma.curOff);
		//printf("----write dma DMA_DOWN_CW_OFFSET0_INITIATOR:0x%x\n", this->initiator_dma.curOff);
		this->initiator_dma_update = 0;
	}
	LeaveCriticalSection(&this->initiator_dma.cs);

	return wcnt;
}
#else
INT32  SRIO::Send_INITIATOR_Packet(PSRIO_TX_INITIATOR_PKT array, UINT32 numPkt)
{
	int i = 0;
	UINT64 timer = 0;
	UINT32 wcnt = 0;
	UINT32 total_len = 0;
	UINT32 offset = 0;
	UINT32 buffer_tail = 0;
	UINT32 buffer_head = 0;
	UINT32 print_size = 0;
	UINT32 copy_len = 0;
	UINT32 temp_copy = 0;
	UINT32 remain_copy = 0;
	UINT32 data_offset = 0;
	EnterCriticalSection(&this->initiator_dma.cs);
	UINT32 cr = this->ReadChannelReg(DMA_DOWN_CR_OFFSET0_INITIATOR);
	UINT32 free_buffer = 0;
	free_buffer = (this->initiator_dma.curOff >= cr) ? (this->initiator_dma.len - (this->initiator_dma.curOff - cr) - 0x400) : (cr - this->initiator_dma.curOff - 0x400);//还能写多少数据
	UINT32 require_buffer = numPkt*(array->data_len + 32);

	//记录时间，只在第一次或是重置后更新
	if (initiator_dma_update == 0)
	{
		QueryPerformanceFrequency(&this->initiator_dma.freq);
		QueryPerformanceCounter(&this->initiator_dma.start_time);
	}

	timer = MicroTimer::TimerSet(1000000);
	while (wcnt < numPkt)
	{
		if (free_buffer<require_buffer)
		{
			cr = this->ReadChannelReg(DMA_DOWN_CR_OFFSET0_INITIATOR);
			free_buffer = (this->initiator_dma.curOff >= cr) ? (this->initiator_dma.len - (this->initiator_dma.curOff - cr) - 0x400) : (cr - this->initiator_dma.curOff - 0x400);
			//printf("wait...DOWN_CW_OFFSET:%x,DOWN_CR_OFFSET:%x\n", this->initiator_dma.curOff, cr);
			if (MicroTimer::TimerCheck(timer)) {
				LeaveCriticalSection(&this->initiator_dma.cs);
				return SRIO_ERR_TX_FAIL;
			}
			MicroTimer::MicroDelay(100);
			continue;
		}
		if ((this->initiator_dma.curOff + (array->data_len + 32)) > this->initiator_dma.len)//超边界
		{
			if (this->passthrough)
			{
				copy_len = this->payload_len + 8 + 32;//多算一个hello头
			}
			else
			{
				copy_len = this->payload_len + 32;
			}
			//先拷贝DMA剩余空间
			buffer_tail = this->initiator_dma.len - this->initiator_dma.curOff;
			//printf("initiator_dma buffer_tail=%x\n", buffer_tail);
			if (buffer_tail != 0) //为0这种情况是刚好用完DMA空间，不用翻转拼接，直接拷贝数据即可
			{
				memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], (PUINT8)array, buffer_tail);
				//printf("initiator_dma buffer is full,so copy 0x%x bytes firstly\n", buffer_tail);
			}

			//再回到起始地址拷贝剩余数据
			buffer_head = (array->data_len + 32) - buffer_tail;
			//printf("initiator_dma buffer_head=%x\n", buffer_head);
			if (buffer_head != 0)
			{
				this->initiator_dma.curOff = 0;
				memcpy((PUINT8)&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], ((PUINT8)array + buffer_tail), buffer_head);
				//printf("initiator_dma buffer is full,so copy 0x%x bytes secondly\n", buffer_head);
				total_len = buffer_head;	//(payload + hello header) + pkt header
				this->initiator_dma.curOff += total_len;
			}
			else if (buffer_head == 0)	//刚好用完DMA整个空间，指针应该重新回到起点
			{
				this->initiator_dma.curOff = 0;
			}
			//偏移长度32字节对齐
			if (this->initiator_dma.curOff % 32)
				this->initiator_dma.curOff = (this->initiator_dma.curOff / 32 + 1) * 32;
			if (this->initiator_dma.curOff > this->initiator_dma.len)//超边界
				this->initiator_dma.curOff = 0;
		}
		else
		{
			if (this->passthrough)
			{
				copy_len = this->payload_len + 8 + 32;//多算一个hello头
			}
			else
			{
				copy_len = this->payload_len + 32;
			}
			memcpy(&this->initiator_dma.usrAddr[this->initiator_dma.curOff >> 2], array, copy_len);
#ifdef _PRINT_DMA_DATA_
			this->TXDmaFile.write((char*)((PUCHAR)this->initiator_dma.usrAddr + this->initiator_dma.curOff), copy_len);
#endif // _PRINT_DMA_DATA_
			total_len = array->data_len + 32;	//(payload + hello header) + pkt header
			this->initiator_dma.curOff += total_len;
			if (this->initiator_dma.curOff % 32)
				this->initiator_dma.curOff = (this->initiator_dma.curOff / 32 + 1) * 32;
			if (this->initiator_dma.curOff >= this->initiator_dma.len)//超边界
				this->initiator_dma.curOff = 0;

		}
		wcnt++;

	}
	this->initiator_dma_update += total_len;
	if (this->initiator_dma_update >= SHOLD_UPDTAE)
	{
		this->WriteChannelReg(DMA_DOWN_CW_OFFSET0_INITIATOR, this->initiator_dma.curOff);
		//printf("----write dma DMA_DOWN_CW_OFFSET0_INITIATOR:0x%x\n", this->initiator_dma.curOff);
		this->initiator_dma_update = 0;
	}
	LeaveCriticalSection(&this->initiator_dma.cs);

	return wcnt;
}
#endif
UINT32  SRIO::Send_TARGET_Packet(PSRIO_TX_TARGET_PKT array, UINT32 numPkt)
{
	int i = 0;
	UINT64 timer = 0;
	UINT32 wcnt = 0;
	UINT32 total_len = 0;
	UINT32 offset = 0;
	UINT32 buffer_tail = 0;
	UINT32 buffer_head = 0;
	UINT32 print_size = 0;
	UINT32 copy_len = 0;
	UINT32 temp_copy = 0;
	EnterCriticalSection(&this->target_dma.cs);
	UINT32 cr = this->ReadChannelReg(DMA_DOWN_CR_OFFSET0_INITIATOR);
	if (this->target_dma.curOff == cr)this->txEmptyCnt++;
	timeout_flag = true;
	timer = MicroTimer::TimerSet(1000000);
	while (wcnt < numPkt) {
		if ((((this->target_dma.curOff + (array->data_len + 32)) % this->target_dma.len) == cr)) { //DMA 满
			this->txFullCnt++;
			if (MicroTimer::TimerCheck(timer)) {
				LeaveCriticalSection(&this->target_dma.cs);
				return wcnt;
			}

			this->WriteChannelReg(DMA_DOWN_CW_OFFSET1_TARGET, this->target_dma.curOff);

			MicroTimer::MicroDelay(100);
			cr = this->ReadChannelReg(DMA_DOWN_CW_OFFSET1_TARGET);
			continue;
		}
		timer = MicroTimer::TimerSet(1000000);
		if ((this->target_dma.curOff + (array->data_len + 32)) > this->target_dma.len)//超边界
		{
			//先拷贝DMA剩余空间
			buffer_tail = this->target_dma.len - this->target_dma.curOff;
			//printf("target_dma buffer_tail=%x\n", buffer_tail);
			if (buffer_tail != 0) //为0这种情况是刚好用完DMA空间，不用翻转拼接，直接拷贝数据即可
			{
				memcpy((PUINT8)&this->target_dma.usrAddr[this->target_dma.curOff >> 2], (PUINT8)array, buffer_tail);
				//printf("target_dma buffer is full,so copy 0x%x bytes firstly\n", buffer_tail);
			}
			//再回到起始地址拷贝剩余数据
			buffer_head = (array->data_len + 32) - buffer_tail;
			//printf("target_dma buffer_head=%x\n", buffer_head);
			if (buffer_head != 0)
			{
				this->target_dma.curOff = 0;
				memcpy((PUINT8)&this->target_dma.usrAddr[this->target_dma.curOff >> 2], ((PUINT8)array + (buffer_tail)), buffer_head);
				//printf("target_dma buffer is full,so copy 0x%x bytes secondly\n", buffer_head);
				total_len = buffer_head;	//(payload + hello header) + pkt header
				this->target_dma.curOff += total_len;
			}
			else if (buffer_head == 0)	//刚好用完DMA整个空间，指针应该重新回到起点
			{
				this->target_dma.curOff = 0;
			}
			//偏移长度32字节对齐
			if (this->target_dma.curOff % 32)
				this->target_dma.curOff = (this->target_dma.curOff / 32 + 1) * 32;
			if (this->target_dma.curOff > this->target_dma.len)//超边界
				this->target_dma.curOff = 0;
		}
		else
		{
			if (this->passthrough)
			{
				copy_len = this->payload_len + 8 + 32;//多算一个hello头
			}
			else
			{
				copy_len = this->payload_len + 32;
			}
			temp_copy = 40;//包头加hello头
			memcpy(&this->target_dma.usrAddr[this->target_dma.curOff >> 2], array, temp_copy);
			if (copy_len > temp_copy)
			{
				//因为是结构体内部动态分配的地址，所以data段地址和hd的地址并不连续，必须分开拷贝
				memcpy(((PUINT8)&this->target_dma.usrAddr[this->target_dma.curOff >> 2] + temp_copy), array->data, copy_len - temp_copy);
			}
			total_len = array->data_len + 32;	//(payload + hello header) + pkt header
			this->target_dma.curOff += total_len;
			if (this->target_dma.curOff % 32)
				this->target_dma.curOff = (this->target_dma.curOff / 32 + 1) * 32;
			if (this->target_dma.curOff >= this->target_dma.len)//超边界
				this->target_dma.curOff = 0;
		}
		this->WriteChannelReg(DMA_DOWN_CW_OFFSET1_TARGET, this->target_dma.curOff);
		//printf("----write dma DMA_DOWN_CW_OFFSET1_TARGET:0x%x\n", this->target_dma.curOff);
		wcnt++;
		// 发送统计
		traceSendStat.totalByteCnt += (array[wcnt].data_len);
		traceSendStat.totalPacketCnt++;
		traceSendStat.FtypeByteCnt[array[wcnt].hd.com.ftype] += (array[wcnt].data_len);
		traceSendStat.FtypePacketCnt[array[wcnt].hd.com.ftype]++;

		tracePortSendStat[array[wcnt].srcId].totalByteCnt += (array[wcnt].data_len);
		tracePortSendStat[array[wcnt].srcId].totalPacketCnt++;
		tracePortSendStat[array[wcnt].srcId].FtypeByteCnt[array[wcnt].hd.com.ftype] += (array[wcnt].data_len);
		tracePortSendStat[array[wcnt].srcId].FtypePacketCnt[array[wcnt].hd.com.ftype]++;
	}

	return wcnt;
}

#ifdef _DEBUG
#include<iostream>
#include<iomanip>
#endif

BOOL   SRIO::CdcmClockSet(const UINT32 *regs)
{
	this->mtxCdcm->lock(INFINITE);

	std::this_thread::sleep_for(std::chrono::milliseconds(100));

	this->WriteReg(SRIO_CDCM_LOCK, 0);
	this->CdcmReset();
	for (UINT32 i = 0; i < 21; i++){
		this->WriteCdcmReg(i, regs[i]);
	}
	this->CdcmUnreset();

	UINT64 timer = MicroTimer::TimerSet(100000);
	while (true) {
		if (!(this->ReadCdcmReg(21) & 4)) {
			break;
		}
		if (MicroTimer::TimerCheck(timer)) {
			this->CdcmUnreset();
			this->mtxCdcm->unlock();
			return false;
		}
		MicroTimer::MicroDelay(1000);
	}
	this->WriteReg(SRIO_TEST_REG, this->Cdcm_rate);
	this->WriteReg(SRIO_CDCM_LOCK, 1);
	MicroTimer::MicroDelay(1000);

	this->WriteReg(SRIO_RESET_IP0, 0x1);

	this->WriteReg(SRIO_RESET_IP1, 0x1);
	if (global[0] != NULL)
	{
		SRIODMA_Init(global[0], 0);
	}
	if (global[1] != NULL)
	{
		SRIODMA_Init(global[1], 0);
	}
	this->mtxCdcm->unlock();

	std::this_thread::sleep_for(std::chrono::milliseconds(100));

	return true;
}

BOOL   SRIO::CdcmClockSetInit(const UINT32 *regs)
{
	if (this->ReadReg(SRIO_TEST_REG))
	{
		return true;
	}

	this->mtxCdcm->lock(INFINITE);

	std::this_thread::sleep_for(std::chrono::milliseconds(100));

	this->WriteReg(SRIO_CDCM_LOCK, 0);
	this->CdcmReset();
	for (UINT32 i = 0; i < 21; i++) {
		this->WriteCdcmReg(i, regs[i]);
	}
	this->CdcmUnreset();

	UINT64 timer = MicroTimer::TimerSet(1000000);
	UINT32 value = 0;
	while (true) {
		value = this->ReadCdcmReg(21);
		//printf("value(0x21):%x\n",value);
		//value = this->ReadCdcmReg(40);
		//printf("value(0x40):%x\n", value);
		if (!(value & 4)) {
			break;
		}
		if (MicroTimer::TimerCheck(timer)) {
			this->CdcmUnreset();
			this->mtxCdcm->unlock();
			return false;
		}
		MicroTimer::MicroDelay(1000);
	}
	this->WriteReg(SRIO_CDCM_LOCK, 1);
	this->WriteReg(SRIO_TEST_REG, this->ReadReg(SRIO_TEST_REG) | 1);
	MicroTimer::MicroDelay(1000);
	this->WriteReg(SRIO_RESET_IP0, 0xFFFFFFFF);
	this->WriteReg(SRIO_RESET_IP1, 0xFFFFFFFF);
	this->mtxCdcm->unlock();

	std::this_thread::sleep_for(std::chrono::milliseconds(100));

	return true;
}

void SRIO::RxDataInterrupt()
{
	static UINT32 maxcnt = 0;
	UINT32      end_size = 0;
	UINT32      cur_size = 0;
	UINT32      buf_size = this->rxdma.len;
	PUINT32		temp_addr = NULL;
	UINT32		payload_len = 0;
	UINT32		total_len = 0;
	UINT32		temp = 0;

	// 超过1个包时留1个包不读，第二次读到只有1个包则全部读取。
	static bool   lastget = false;
	static UINT32 lastcnt = 0;
	if (!this->irq_dma.load(std::memory_order_acquire))
	{
		//printf("no dma irq...\n");
		return;
	}

	UINT32 cw = this->ReadChannelReg(DMA_UP_CW_OFFSET);
	UINT32 cr = this->ReadChannelReg(DMA_UP_CR_OFFSET);
	//this->WriteChannelReg(DMA_UP_CR_OFFSET, cw);
	//return;
	size_t rcnt = 0;
	if ((cw == this->rxdma.curOff) || (cw > buf_size)) {
		MicroTimer::MicroDelay(100);
		lastget = false;
		return;
	}

	end_size = buf_size - this->rxdma.curOff; //剩余空间长度
	//curcnt = cw - cr;
	cur_size = ((cw + buf_size) - this->rxdma.curOff) % buf_size;
	maxcnt = (std::max)(maxcnt, cur_size);
	//默认拷贝长度32字节对齐
	if (end_size > cur_size)
	{
		temp_addr = (PUINT32)((PUCHAR)this->rxdma.usrAddr + this->rxdma.curOff);

		rcnt = rxbuf.Push(((PUCHAR)this->rxdma.usrAddr + this->rxdma.curOff), cur_size);
		temp = cur_size;
		//接收完读一次时间戳
		if (rxdelay_test)
		{
			reg_rxtag[0] = this->ReadReg(TIME_TAG_0);
			reg_rxtag[1] = this->ReadReg(TIME_TAG_1);
			reg_rxtag[2] = this->ReadReg(TIME_TAG_2);
		}

		while(rcnt < temp)//入队不够,剩余数据再次入队
		{
			temp = cur_size - rcnt;
			rcnt = rxbuf.Push(((PUCHAR)this->rxdma.usrAddr + this->rxdma.curOff + rcnt), temp);
			if (rcnt == temp)
				break;
		}
		totalInLineByteCnt += rcnt;
#ifdef _PRINT_DMA_DATA_
		this->RXDmaFile.write((char*)((PUCHAR)this->rxdma.usrAddr + this->rxdma.curOff), cur_size);
#endif // _PRINT_DMA_DATA_
		this->rxdma.curOff += (UINT32)cur_size;
		if (this->rxdma.curOff >= buf_size)
			this->rxdma.curOff -= buf_size;
		this->totalRecvByteCnt += (UINT32)cur_size;
		this->WriteChannelReg(DMA_UP_CR_OFFSET, this->rxdma.curOff);
	}
	else 
	{
		temp_addr = (PUINT32)((PUCHAR)this->rxdma.usrAddr + this->rxdma.curOff);
		rcnt = rxbuf.Push(((PUCHAR)this->rxdma.usrAddr + this->rxdma.curOff), end_size);
		temp = end_size;
		//接收完读一次时间戳
		if (rxdelay_test)
		{
			reg_rxtag[0] = this->ReadReg(TIME_TAG_0);
			reg_rxtag[1] = this->ReadReg(TIME_TAG_1);
			reg_rxtag[2] = this->ReadReg(TIME_TAG_2);
		}
		while (rcnt < temp)//入队不够,剩余数据再次入队
		{
			temp = end_size - rcnt;
			rcnt = rxbuf.Push(((PUCHAR)this->rxdma.usrAddr + this->rxdma.curOff + rcnt), temp);
			if (rcnt == temp)
				break;
		}
		totalInLineByteCnt += rcnt;
#ifdef _PRINT_DMA_DATA_
		this->RXDmaFile.write((char*)((PUCHAR)this->rxdma.usrAddr + this->rxdma.curOff), end_size);
#endif // _PRINT_DMA_DATA_
		this->rxdma.curOff += (UINT32)end_size;
		if (this->rxdma.curOff >= buf_size)
			this->rxdma.curOff -= buf_size;
		this->totalRecvByteCnt += (UINT32)end_size;
		this->WriteChannelReg(DMA_UP_CR_OFFSET, this->rxdma.curOff);
		//if (rcnt == end_size)
		if((cur_size - end_size)>0)
		{
			temp_addr = this->rxdma.usrAddr;

			rcnt = rxbuf.Push(((PUCHAR)this->rxdma.usrAddr), cur_size - end_size);
			temp = (cur_size - end_size);
			//接收完读一次时间戳
			if (rxdelay_test)
			{
				reg_rxtag[0] = this->ReadReg(TIME_TAG_0);
				reg_rxtag[1] = this->ReadReg(TIME_TAG_1);
				reg_rxtag[2] = this->ReadReg(TIME_TAG_2);
			}
			while (rcnt < temp)//入队不够,剩余数据再次入队
			{
				temp = (cur_size - end_size) - rcnt;
				rcnt = rxbuf.Push(((PUCHAR)this->rxdma.usrAddr + this->rxdma.curOff + rcnt), temp);
				if (rcnt == temp)
					break;
			}
			totalInLineByteCnt += rcnt;
#ifdef _PRINT_DMA_DATA_
			this->RXDmaFile.write((char*)((PUCHAR)this->rxdma.usrAddr), (cur_size - end_size));
#endif // _PRINT_DMA_DATA_
			this->rxdma.curOff += (UINT32)(cur_size - end_size);
			if (this->rxdma.curOff >= buf_size)
				this->rxdma.curOff -= buf_size;
			this->totalRecvByteCnt += (UINT32)(cur_size - end_size);

			this->WriteChannelReg(DMA_UP_CR_OFFSET, this->rxdma.curOff);
		}
	}

	this->irq_dma = false;
	this->irq_dma.store(std::memory_order_release);
	if (rcnt == 0) {
		MicroTimer::MicroDelay(1000);
	}
}

int SRIO::NrInterrupt(int ch)
{
	PUINT32 bar0 = global_bar0;
	if (bar0 == nullptr) {
		return SRIO_ERR_DEV_OPEN;
	}
	UINT32	ch_offset = 0x10000 * ch;
	SRIO_TX_TARGET_PKT tpkt;
	UINT16	NR_Src_ID = 0;
	UINT16	NR_Dest_ID = 0;
	UINT32	NR_Src_TID = 0;
	UINT32	NR_Prio = 0;
	UINT32	NR_Len = 0;
	UINT32	NR_Addr_L = 0;
	UINT64	NR_Addr_H = 0;
	UINT64  NR_Addr = 0;
	UINT32	NR_Req_Cnt = 0;
	UINT32	NR_FIFO = 0;
	UINT32	NR_LPTA = 0;
	UINT32  NR_ID = 0;
	UINT32	i = 0;
	static UINT32 NrSeqNo = 0;
	UINT32 NRReg_tag_old[3] = { 0 };
	UINT32 NRReg_tag_new[3] = { 0 };
	static SRIO_RX_TIMETAG old_time_tag = { 0 };
	static SRIO_RX_TIMETAG new_time_tag = { 0 };
	//回复需用TARGET下行格式
	memset(&tpkt, 0, sizeof(SRIO_TX_TARGET_PKT));
	NR_FIFO = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_NR_FIFO_STATUS) / 4);
	//printf("ch%d-NR_FIFO:%x\n", ch, NR_FIFO);
	NR_Req_Cnt = (NR_FIFO >> 16) & 0xFF;
	UINT64 timer = MicroTimer::TimerSet(5000000);
	SRIO_CALLBACK		tempcall;
	SRIO_HEADER			rpkt;
	SRIO_DATA_INFO		info;
	memset(&rpkt, 0, sizeof(SRIO_HEADER));
	memset(&info, 0, sizeof(SRIO_DATA_INFO));
	for (i = 0; i < NR_Req_Cnt; i++)
	{
		NR_ID = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_NR_ID) / 4);
		NR_Src_ID = NR_ID & 0xFFFF;
		NR_Dest_ID = (NR_ID >> 16) & 0xFFFF;
		NR_LPTA = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_NR_L_P_T_A) / 4);
		NR_Addr_L = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_NR_ADDR_L) / 4);
		NR_Addr_H = (NR_LPTA & 3) << 32;
		NR_Addr = NR_Addr_H + NR_Addr_L;
		NR_Src_TID = (NR_LPTA >> 2) & 0xFF;
		NR_Prio = (NR_LPTA >> 10) & 0x3;
		NR_Len = (NR_LPTA >> 12) & 0x1FF;
		NRReg_tag_new[0] = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_NR_TIME_TAG_0) / 4);
		NRReg_tag_new[1] = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_NR_TIME_TAG_1) / 4);
		NRReg_tag_new[2] = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_NR_TIME_TAG_2) / 4);
		memcpy((PUINT8)&new_time_tag, (PUINT8)&NRReg_tag_new,sizeof(SRIO_RX_TIMETAG));
		printf("\nnread request:\n");
		PrintTimestamp(new_time_tag, old_time_tag);
		printf("\n");
		memcpy((PUINT8)&old_time_tag, (PUINT8)&new_time_tag, sizeof(SRIO_RX_TIMETAG));
		tpkt.SOF_mesg = 0xAAAA5555;
		tpkt.data_len = NR_Len + 8;//回复时多加一个hello 头
		tpkt.srcId = NR_Src_ID;
		tpkt.dstId = NR_Dest_ID;
		tpkt.hd.resp.crf = 0;
		tpkt.hd.resp.e = 0;
		tpkt.hd.resp.prio = NR_Prio;
		tpkt.hd.resp.ftype = FTYPE_RESP;
		tpkt.hd.resp.ttype = TTYPE_RESP_DATA;
		tpkt.hd.resp.taginfo = NR_Src_TID;

		//请求包需要自行组包回调给上位机
		info.Data_Type = nread;
		info.SeqNo = NrSeqNo;
		NrSeqNo++;
		memcpy((PUINT8)&info.TimeTag, NRReg_tag_new, sizeof(SRIO_RX_TIMETAG));
		info.union_data.IO_info.addr = NR_Addr_L;
		info.union_data.IO_info.ftype = FTYPE_NREAD;
		info.union_data.IO_info.crf = 0;
		info.union_data.IO_info.prio = NR_Prio - 1;
		info.union_data.IO_info.ttype = TTYPE_RESP;
		rpkt.nread.addr = (NR_Addr_H << 32 | NR_Addr_L);
		rpkt.nread.crf = 0;
		rpkt.nread.ftype = FTYPE_NREAD;
		rpkt.nread.ttype = TTYPE_RESP;
		rpkt.nread.prio = NR_Prio - 1;//FPGA传上来的已经自加1了
		rpkt.nread.size = 8;
		rpkt.nread.srctid = NR_Src_TID;
		tempcall = ioCall;
		if (tempcall)
		{
			tempcall(this, &NR_Src_ID, &NR_Dest_ID, &info, 8, (PUINT8)&rpkt);
		}

		global[ch]->Nr_Cur_Tid = NR_Src_TID;
		global[ch]->payload_len = NR_Len + 8;
		global[ch]->agentMem.memcpy_out(tpkt.data, NR_Addr, NR_Len);
		global[ch]->treqNRSendCnt++;
		global[ch]->Send_TARGET_Packet(&tpkt, 1);

	}
}

int SRIO::DbInterrupt(int ch)
{
	PUINT32 bar0 = global_bar0;
	if (bar0 == nullptr) {
		return SRIO_ERR_DEV_OPEN;
	}
	SRIO_HEADER			rpkt;
	SRIO_DATA_INFO		info;
	UINT32	ch_offset = 0x10000 * ch;
	UINT16	DB_Src_ID = 0;
	UINT16	DB_Dest_ID = 0;
	UINT32	DB_Data = 0;
	UINT32	DB_DBL_ID = 0;
	UINT32	DB_Req_Cnt = 0;
	UINT32	DB_FIFO = 0;
	UINT32	i = 0;
	SRIO_RX_TIMETAG time_tag;
	UINT32 DBReg_tag[3] = { 0 };
	static SRIO_RX_TIMETAG old_time_tag = { 0 };
	static SRIO_RX_TIMETAG new_time_tag = { 0 };
	SRIO_CALLBACK tempcall;
	static UINT32 DbrSeqNo = 0;
	DB_FIFO = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_DBL_FIFO_STATUS) / 4);
	DB_Req_Cnt = (DB_FIFO >> 16) & 0xFF;

	for (i = 0; i < DB_Req_Cnt; i++)
	{
		this->treqDbRecvCnt++;
		DB_DBL_ID = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_DBL_ID) / 4);
		DB_Src_ID = DB_DBL_ID & 0xFFFF;
		DB_Dest_ID = (DB_DBL_ID >> 16) & 0xFFFF;
		DB_Data = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_DBL_INFO) / 4) & 0xFFFF;
		DBReg_tag[0] = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_DBL_TIME_TAG_0) / 4);
		DBReg_tag[1] = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_DBL_TIME_TAG_1) / 4);
		DBReg_tag[2] = *(bar0 + (SRIO_CTRL_CH_SECTION + ch_offset + TARGET_DBL_TIME_TAG_2) / 4);
		memcpy((PUINT8)&time_tag, DBReg_tag, sizeof(SRIO_RX_TIMETAG));
		memcpy((PUINT8)&new_time_tag, (PUINT8)&DBReg_tag, sizeof(SRIO_RX_TIMETAG));
		printf("\nDoorbell...:\n");
		PrintTimestamp(new_time_tag, old_time_tag);
		printf("\n");
		memcpy((PUINT8)&old_time_tag, (PUINT8)&new_time_tag, sizeof(SRIO_RX_TIMETAG));
		//请求包需要自行组包回调给上位机
		info.Data_Type = doorbell;
		info.SeqNo = DbrSeqNo;
		DbrSeqNo++;
		memcpy((PUINT8)&info.TimeTag, DBReg_tag, sizeof(SRIO_RX_TIMETAG));
		info.union_data.Db_info.info = DB_Data;
		info.union_data.Db_info.crf = 0;
		info.union_data.Db_info.prio = 0;
		info.union_data.Db_info.ftype = FTYPE_DB;
		info.union_data.Db_info.ttype = 0;
		tempcall = dbCall;
		if (tempcall) 
		{
			tempcall(this, &DB_Src_ID, &DB_Dest_ID, &info, 2, (PUINT8)&DB_Data);
		}
	}
}
void SRIO::RxMesgThread()
{
	SRIO_RX_PKT rpkt;
	SRIO_DATA_INFO info;
	PUINT8 rdata = (PUINT8)malloc(8192+32);//避免对齐时越界
	memset(rdata, 0, (8192 + 32));
	size_t rcnt = 0;
	size_t nr_pkt_cnt = 0;
	size_t read_len = 0;
	size_t total_needread = 0;
	size_t nread_len = 0;
	size_t hd_len = this->passthrough ? RX_COM_Len_Passthrough : RX_COM_Len;
	SRIO_CALLBACK		tempcall;
	SRIO_MonCALLBACK	Montempcall;
	static SRIO_RX_TIMETAG old_time_tag = { 0 };
	UINT32 checkID = 0;
	UINT32 txcnt = 0;
	UINT32 rxcnt = 0;
	while (this->threadFlag) {
		// 从缓冲器中预读取包头信息
		if (rxbuf.Read((PUINT8)&rpkt, hd_len) < hd_len)
		{
			//数据不足，等待
			rxbuf.WaitUntil(2);
			continue;
		}
		//验证SOF
		if (rpkt.SOF_mesg != 0xaaaa5555)
		{
			UINT8 dummy[32];
			rxbuf.ReadAndPop(dummy, 32);//不是有效数，丢弃
			continue;
		}

		//接收延迟测试
		if (rxdelay_test)
		{
			memcpy((PUINT8)&old_time_tag, (PUINT8)&reg_rxtag, sizeof(SRIO_RX_TIMETAG));
			printf("=====rx_delaytest=====\n");
			PrintTimestamp(old_time_tag, rpkt.time);
			printf("======================\n");
			printf("\n");

			//rxdelay_test = 0;
		}

		this->totalRecvCnt++;
		//信息提取
		info.Data_Type = rpkt.data_type;
		info.SeqNo = rpkt.SeqNo;
		info.TimeTag = rpkt.time;
		//info.union_data.SRIO_Addr = rpkt.Addr;
		// 从缓冲器中读取数据信息(32字节对齐，避免乱序)
		if (rpkt.data_len % 32)
			read_len = (rpkt.data_len / 32 + 1) * 32;
		else
			read_len = rpkt.data_len;
		total_needread = read_len + hd_len;
		//printf("num%d packet total_needread:%x\n", this->totalRecvCnt, total_needread);
		if (rxbuf.GetUsedSize() < total_needread)
		{
			//数据不完整，等待
			rxbuf.WaitUntil(2);
			continue;
		}
		rcnt = rxbuf.ReadAndPop(rdata, total_needread);//这里rdata带hello头
		if (rcnt == 0)
		{ // 读取失败,丢包统计
			switch (rpkt.data_type)
			{
			case pass_through:     //透传
				break;
			case nread:
				this->treqNrDropCnt++;
				break;
			case target_nw:
				this->treqNWDropCnt++;
				break;
			case target_nwresp:
				this->treqNWRespDropCnt++;
				break;
			case target_sw:
				this->treqSWDropCnt++;
				break;
			case target_message:
				this->treqMgDropCnt++;
				break;
			case target_datastream:
				this->treqDsDropCnt++;
				break;
			case direct_mom_send:
				this->treqMonTxDropCnt++;
				break;
			case direct_mom_recv:
				this->treqMonRxDropCnt++;
				break;
			case spectrum_mom:
				this->treqSpectDropCnt++;
				break;
			default:
				this->unknownDropCnt++;
				break;
			}
			rxbuf.WaitUntil(2);
			continue;
		}
		this->totalOutLineByteCnt += rcnt;
		// 通信统计
		switch (rpkt.data_type)
		{
		case pass_through:     //透传
			break;
		case nread:
			//time_tag[nr_pkt_cnt] = rpkt.time;
			if (rpkt.srcId == checkID)
			{
				PrintTimestamp(rpkt.time, old_time_tag);
				old_time_tag = rpkt.time;
				checkID++;
			}

			nread_len = rpkt.data_len;
			memcpy(bufferA, (PUINT8)&rpkt.srcId, 4);//拷贝srcID dstID
			memcpy(bufferA + 4, (PUINT8)&nread_len, 2);//拷贝nread长度
			memcpy(bufferA + 6, rdata + hd_len, rpkt.data_len);
			SetEvent(data_arrived_event);
			break;
		case target_nw:
			info.union_data.IO_info.ftype = FTYPE_NWRITE;
			info.union_data.IO_info.ttype = TTYPE_NWRITE;
			this->treqNWRecvCnt++;
			break;
		case target_nwresp:
			info.union_data.IO_info.ftype = FTYPE_NWRITE;
			info.union_data.IO_info.ttype = TTYPE_NWRITE_R;
			this->treqNWRespRecvCnt++;
			break;
		case direct_mom_send:
			if (this->monflag)
			{
				SRIO_MON_PKT pPktBuf;
				this->treqMonTxCnt++;
				Montempcall = monCall;
				pPktBuf.dstid = rpkt.dstId;
				pPktBuf.srcid = rpkt.srcId;
				pPktBuf.seqnum = ++this->seqnumTX;

				pPktBuf.len = rpkt.data_len;
				pPktBuf.timetag.hour = rpkt.time.hour;
				pPktBuf.timetag.min = rpkt.time.min;
				pPktBuf.timetag.sec = rpkt.time.sec;
				pPktBuf.timetag.ms = rpkt.time.ms;
				pPktBuf.timetag.us = rpkt.time.us;
				pPktBuf.timetag.ns = rpkt.time.cnt;
				pPktBuf.dir = Transmit;
				if (rpkt.data_len > 8)
				{
					memcpy((PUINT8)&pPktBuf.hd, rdata + hd_len, 8);
					memcpy(pPktBuf.data, rdata + hd_len + 8, rpkt.data_len - 8);
				}
				else
				{
					memcpy((PUINT8)&pPktBuf.hd, rdata + hd_len, 8);
				}
				if (Montempcall)
				{
					Montempcall(this, rpkt.data_len, &pPktBuf);
				}
			}
			if (txdelay_test)
			{
				memcpy((PUINT8)&old_time_tag, (PUINT8)&reg_txtag[0], sizeof(SRIO_RX_TIMETAG));
				printf("=====tx_delaytest=====\n");
				PrintTimestamp(rpkt.time, old_time_tag);
				printf("======================\n\n");
				txdelay_test = 0;
				//this->MonStop(Transmit);
			}
			break;
		case direct_mom_recv:
			if (this->monflag)
			{
				this->treqMonRxCnt++;
				SRIO_MON_PKT pPktBuf;
				Montempcall = monCall;
				pPktBuf.dstid = rpkt.dstId;
				pPktBuf.srcid = rpkt.srcId;
				pPktBuf.seqnum = ++this->seqnumRX;
				//pPktBuf[i].dir = rpkt.dir ? 3 : 2;
				pPktBuf.len = rpkt.data_len;

				pPktBuf.timetag.hour = rpkt.time.hour;
				pPktBuf.timetag.min = rpkt.time.min;
				pPktBuf.timetag.sec = rpkt.time.sec;
				pPktBuf.timetag.ms = rpkt.time.ms;
				pPktBuf.timetag.us = rpkt.time.us;
				pPktBuf.timetag.ns = rpkt.time.cnt;
				pPktBuf.dir = Receive;
				//memcpy(pPktBuf.data, rdata + hd_len, rpkt.data_len);
				if (rpkt.data_len > 8)
				{
					memcpy((PUINT8)&pPktBuf.hd, rdata + hd_len, 8);
					memcpy(pPktBuf.data, rdata + hd_len + 8, rpkt.data_len - 8);
				}
				else
				{
					memcpy((PUINT8)&pPktBuf.hd, rdata + hd_len, 8);
				}
				if (Montempcall) {
					Montempcall(this, pPktBuf.len, &pPktBuf);
				}
			}
			break;
		case target_sw:
			info.union_data.IO_info.ftype = FTYPE_SWRITE;
			info.union_data.IO_info.ttype = 0;
			this->treqSWRecvCnt++;
			break;
		case target_message:
			info.union_data.Msg_info.ftype = FTYPE_MSG;
			info.union_data.Msg_info.ttype = 0;
			info.union_data.Msg_info.letter = rpkt.Addr & 0x3;
			info.union_data.Msg_info.mbox = (rpkt.Addr >> 4) & 0x3F;
			this->treqMgRecvCnt++;
			break;
		case target_datastream:
			//info.union_data.Ds_info.stream = rpkt.Addr & 0x3;
			//info.union_data.Ds_info.cos = (rpkt.Addr >> 4) & 0x3F;
			//info.union_data.Ds_info.crf = 0;
			//info.union_data.Ds_info.prio = 0;
			this->treqDsRecvCnt++;
			break;
		case spectrum_mom:
			this->treqSpectRecvCnt++;
			break;
		default:
			this->unknownDropCnt++;
			break;
		}
		tempcall = ioCall;
		if (tempcall && (rpkt.data_type == target_datastream))//仅用于内回环测试验证
		{
			tempcall(this, &rpkt.srcId, &rpkt.dstId, &info, rpkt.data_len -8, rdata + hd_len + 8);//跳过hello头
		}
		else if (tempcall && (rpkt.data_type != nread) && (rpkt.data_type != direct_mom_recv) && (rpkt.data_type != direct_mom_send))
		{
			tempcall(this, &rpkt.srcId, &rpkt.dstId, &info, rpkt.data_len, rdata + hd_len);
		}
	}
	free(rdata);
}


void SRIO::GetPortStatus(SRIO_PORT_INFO &info)
{
	UINT32 val = this->ReadChannelReg(SRIO_STATUS);
	/*!
	SRIO状态
	Bit[0]{link状态，1'B1=link，1'B0=un-link}
	Bit[1]{port状态，1'B1=ok，1'B0=error}
	Bit[2]{port错误，1'B1=error，1'B0=no error}
	Bit[3]{link宽度，1'B1= X1，1'B0=others}
	Bit[4]{lock时钟，1'B1= 锁定，1'B0=失锁}
	Bit[14:5]{11'D0}
	Bit[15]{1: 速率可调}
	Bit[31:16]{速率，
	[X1/1.25]16'h00，[X1/2.5]16'h01，[X1/3.125]16'h02，[X1/5]16'h03，[X1/6.25]16'h04,
	[X2/1.25]16'h10，[X2/2.5]16'h11，[X2/3.125]16'h12，[X2/5]16'h13，[X2/6.25]16'h14，
	[X4/1.25]16'h20，[X4/2.5]16'h21，[X4/3.125]16'h22，[X4/5]16'h23，[X4/6.25]16'h24}
*/
	info.linkStatus = (val >> 0) & 1;
	info.portStatus = (val >> 1) & 1;
	info.portError  = (val >> 2) & 1;
	info.negWidth   = (val >> 3) & 1;
	info.laneWidth  = (val >> 20) & 0xF;
	if (this->cur_ch == 0)
	{
		val = this->ReadReg(SRIO_STATUS0);
		info.rateAdjust = (val >> 1) & 1;
	}
	else if (this->cur_ch == 1)
	{
		val = this->ReadReg(SRIO_STATUS1);
		info.rateAdjust = (val >> 1) & 1;
	}
}

void SRIO::GetVersion(PSRIO_VERSION ver)
{
	ver->verAPI = SRIO_API_VER;
	_snprintf(ver->buildAPI, strlen(GEN_DATE_TIME_STR), "%s", GEN_DATE_TIME_STR);
	// FPGA的版本未添加
	ver->verFPGA = this->ReadReg(FPGA_VER);
	_snprintf(ver->buildFPGA, 20, "%X %X", 
		this->ReadReg(VER_DATE_SN0),
		this->ReadReg(VER_DATE_SN1));
}

void SRIO::SetTimeMode(UINT32 tmode)
{
	tmode &= 3;

	this->WriteReg(SRIO_TIME_MODE, tmode);
	if (tmode == 3) {
		this->WriteReg(SRIO_TIME_CNT_EN, 1);
	}
	else {
		this->WriteReg(SRIO_TIME_CNT_EN, 0);
	}

	if (tmode == 0) {
		this->SetLocalTimeToHardware();
	}
}

void SRIO::SetLocalTimeToHardware()
{
	struct tm now;
	wTarget::GetCurrentTimeCode(now);

	unsigned int val = (HEX2BCD((unsigned int)(now.tm_year - 100)) & 0xFF) << 16;
	val |= (HEX2BCD((unsigned int)(now.tm_mon + 1)) & 0xFF) << 8;
	val |= (HEX2BCD((unsigned int)now.tm_mday) & 0xFF) << 0;
	this->WriteReg(SRIO_TIME_RTC_H, val);

	val = (HEX2BCD((unsigned int)now.tm_hour) & 0xFF) << 16;
	val |= (HEX2BCD((unsigned int)now.tm_min) & 0xFF) << 8;
	val |= (HEX2BCD((unsigned int)now.tm_sec) & 0xFF) << 0;
	this->WriteReg(SRIO_TIME_RTC_L, val);
}

UINT8 SRIO::RomRead(UINT16 addr)
{
	UINT8 buf[12];
	addr = addr & 0x1FF;
	buf[0] = (UINT8)(0xC0 | (addr >> 4));
	buf[1] = (UINT8)(addr << (8-4));
	this->eeprom.CommonTransfer(8, buf);

	return 0;
}

UINT8 SRIO::RomWriteEnable()
{
	UINT8 buf[12];
	buf[0] = (UINT8)(0x98);
	buf[1] = (UINT8)(0);
	this->eeprom.CommonTransfer(2, buf);

	return 0;
}

UINT8 SRIO::RomWrite(UINT16 addr, UINT8 val)
{
	UINT8 buf[12];
	addr = addr & 0x1FF;
	buf[0] = (UINT8)(0xC0 | (addr >> 4));
	buf[1] = ((UINT8)(addr << (8 - 4)) | (val >> 4));
	buf[1] = val;
	this->eeprom.CommonTransfer(3, buf);

	return 0;
}


INT32 SRIO::SetRate(UINT32 rate)
{
	unsigned int rate_idx = 0;
	switch (rate){
	case 1: rate_idx = 0; break;
	case 2: rate_idx = 1; break;
	case 3: rate_idx = 2; break;
	case 5: rate_idx = 3; break;
	case 6: rate_idx = 4; break;
	default:	return SRIO_ERR_PARAM;
	}

	SRIO_PORT_INFO info;
	this->GetPortStatus(info);

	//// 不可调速率固件返回错误
	//if (!info.rateAdjust)
	//	return SRIO_ERR_PARAM;

	bool bx1 = (info.laneWidth == 1);

	if (rate_idx == 4) // 6G速率使用配置1，其他速率使用CDCM配置0
	{
		Cdcm_rate = 6;
		this->CdcmClockSet(cdcmDefault[1]);
	}
	else
	{
		Cdcm_rate = 1;
		this->CdcmClockSet(cdcmDefault[0]);
	}
	printf("bx1=%d,rate_idx=%d\n",bx1,rate_idx);
#ifdef _RATE_DRP_DEBUG_
	// 配置前读取DRP
	FILE *fp = nullptr;
	for (UINT32 i = 0; i < 310; i++) {
		//fprintf(fp, "reg %3.3X = %4.4X <- %4.4X\n", i, this->DrpRead(this->cur_ch,i), this->drpRateValue[bx1 ? 0 : 1][rate_idx][i]);
		printf("reg %3.3X = %4.4X <- %4.4X\n", i, this->DrpRead(0,i), this->drpRateValue[bx1 ? 0 : 1][rate_idx][i]);
	}

	printf("---------------------------------------------------------\n");
#endif // _RATE_DRP_DEBUG_
	
	{//IP0
		this->WriteReg(SRIO_CONFIG_DONE0, 0);
		if (rate == 3)
		{
			this->WriteReg(SRIO_RATE0, (rate | 0x10));
		}
		else
			this->WriteReg(SRIO_RATE0, rate);

		for (UINT32 i = 0; i < 310; i++) {
			this->DrpWrite(0, i, this->drpRateValue[bx1 ? 0 : 1][rate_idx][i]);
		}

		//this->DrpReset();

#ifdef _RATE_DRP_DEBUG_
		// 配置后读取DRP
		for (UINT32 i = 0; i < 310; i++) {
			//fprintf(fp, "reg %3.3X = %4.4X <- %4.4X\n", i, this->DrpRead(this->cur_ch, i), this->drpRateValue[bx1 ? 0 : 1][rate_idx][i]);
		}

#endif // _RATE_DRP_DEBUG_
		Sleep(10);
		this->WriteReg(SRIO_RESET_IP0, 1);
		Sleep(10);
		if (global[0] != NULL)
		{
			SRIODMA_Init(global[0], 0);
			global[0]->SRIO_SetRxEn(1);
		}
		// 检查时钟是否锁定
		if (this->ReadReg(SRIO_STATUS0) & 0x1)
		{
			printf("IP0 locked\n");
			this->WriteReg(SRIO_CONFIG_DONE0, 1);
		}
		else
		{
			return SRIO_ERR_GTY_UNLOCK;
		}
	}
	
	{//IP1

		this->WriteReg(SRIO_CONFIG_DONE1, 0);
		if (rate == 3)
		{
			this->WriteReg(SRIO_RATE1, (rate | 0x10));
		}
		else
			this->WriteReg(SRIO_RATE1, rate);

		for (UINT32 i = 0; i < 310; i++) {
			this->DrpWrite(1, i, this->drpRateValue[bx1 ? 0 : 1][rate_idx][i]);
		}
		Sleep(10);
		this->WriteReg(SRIO_RESET_IP1, 1);
		Sleep(10);
		if (global[1] != NULL)
		{
			SRIODMA_Init(global[1], 1);
			global[1]->SRIO_SetRxEn(1);
		}
		// 检查时钟是否锁定
		if (this->ReadReg(SRIO_STATUS1) & 0x1)
		{
			printf("IP1 locked\n");
			this->WriteReg(SRIO_CONFIG_DONE1, 1);
		}
		else
		{
			return SRIO_ERR_GTY_UNLOCK;
		}
	}

	return SRIO_API_SUCCESS;
}

INT32 SRIO::GetRate(UINT32 &rate)
{
	UINT32 val = 0;
	if(this->cur_ch==0)
		val = this->ReadReg(SRIO_RATE0);
	else
		val = this->ReadReg(SRIO_RATE1);
	rate = val & 0xf;

	return SRIO_API_SUCCESS;
}

void SRIO::GetWorkStatus(SRIO_WORK_STATUS &status)
{
	//hw计数
	status.hwSpectRecvCnt = this->ReadChannelReg(SRIO_SPEC_RXCNT);
	status.hwSpectDropCnt = this->ReadChannelReg(SRIO_SPEC_OVERFLOW_RXCNT);
	status.hwMonRxCnt = this->ReadChannelReg(SRIO_IO_RXCNT);
	status.hwMonRxDropCnt = this->ReadChannelReg(SRIO_IO_OVERFLOW_RXCNT);
	status.hwMonTxCnt = this->ReadChannelReg(SRIO_IO_TXCNT);
	status.hwMonTxDropCnt = this->ReadChannelReg(SRIO_IO_OVERFLOW_TXCNT);
	status.hwDbRecvCnt = this->ReadChannelReg(RX_DB_REQ_CNT);
	status.hwDbRespCnt = this->ReadChannelReg(RX_NWR_DB_RESP_CNT);
	status.hwDsRecvCnt = this->ReadChannelReg(RX_DS_REQ_CNT);
	status.hwNrRecvCnt = this->ReadChannelReg(RX_NRD_REQ_CNT);
	status.hwNwRecvCnt = this->ReadChannelReg(RX_NW_REQ_CNT);
	status.hwNwrRecvCnt = this->ReadChannelReg(RX_NWR_REQ_CNT);
	status.hwSwRecvCnt = this->ReadChannelReg(RX_SW_REQ_CNT);
	status.hwMgRecvCnt = this->ReadChannelReg(RX_MSG_REQ_CNT);
	status.hwMgRespCnt = this->ReadChannelReg(RX_MSG_RESP_CNT);
	status.hwNrRespCnt = this->ReadChannelReg(RX_NRD_RESP_CNT);

	//sw接收计数
	status.softDbRecvCnt = this->treqDbRecvCnt;
	status.softNrRecvCnt = this->treqNrRecvCnt;
	status.softNWRecvCnt = this->treqNWRecvCnt;
	status.softSWRecvCnt = this->treqSWRecvCnt;
	status.softMgRecvCnt = this->treqMgRecvCnt;
	status.softDsRecvCnt = this->treqDsRecvCnt;
	status.softDbDropCnt = this->treqDbDropCnt;
	status.softNrDropCnt = this->treqNrDropCnt;
	status.softNwDropCnt = this->treqNWDropCnt;
	status.softSwDropCnt = this->treqSWDropCnt;
	status.softMgDropCnt = this->treqMgDropCnt;
	status.softDsDropCnt = this->treqDsDropCnt;
	status.softMonRxCnt = this->treqMonRxCnt;
	status.softMonRxDropCnt = this->treqMonRxDropCnt;
	status.softSpectvCnt = this->treqSpectRecvCnt;
	status.softSpectvDropCnt = this->treqSpectDropCnt;
	status.unknownTypeDropCnt = this->unknownDropCnt;
	//sw发送计数
	status.softMonTxCnt = this->treqMonTxCnt;
	status.softDbSendCnt = this->treqDbSendCnt;
	status.softNrSendCnt = this->treqNRSendCnt;
	status.softNwSendCnt = this->treqNWSendCnt;
	status.softNwrSendCnt = this->treqNWRSendCnt;
	status.softSwSendCnt = this->treqSWSendCnt;
	status.softMgSendCnt = this->treqMgSendCnt;
	status.softDsSendCnt = this->treqDsSendCnt;
	status.softMonTxDropCnt = this->treqMonTxDropCnt;

	status.TXMaxBW = this->ReadChannelReg(SRIO_TX_BW_MAX) * 8;
	status.RXMaxBW = this->ReadChannelReg(SRIO_RX_BW_MAX) * 8;

	status.DDR0_Status = this->ReadReg(DDR_INIT_COM) & 0x1;
	status.DDR1_Status = this->ReadReg(DDR_INIT_COM)>>1 & 0x1;
}

UINT32  SRIO::SRIO_SetSoftEn(UINT32 Option, UINT32 En)
{
	int value = this->ReadChannelReg(SRIO_SOFT_EN);

	if (Option == Transmit)
	{
		if (En)
			this->WriteChannelReg(SRIO_SOFT_EN, BIT_SET(value, 0));
		else
			this->WriteChannelReg(SRIO_SOFT_EN, BIT_CLR(value, 0));
	}
	else if (Option == Receive)
	{
		if (En)
			this->WriteChannelReg(SRIO_SOFT_EN, BIT_SET(value, 1));
		else
			this->WriteChannelReg(SRIO_SOFT_EN, BIT_CLR(value, 1));
	}
	return SRIO_API_SUCCESS;
}

UINT32  SRIO::SRIO_SetRspEn(UINT32 En)
{
	int value = this->ReadReg(SRIO_SOFT_RESP_EN);
	this->RspEn = En;
	if (En)
		this->WriteChannelReg(SRIO_SOFT_RESP_EN, BIT_SET(value, 0));
	else
		this->WriteChannelReg(SRIO_SOFT_RESP_EN, BIT_CLR(value, 0));

	return SRIO_API_SUCCESS;
}

UINT32  SRIO::SRIO_SetRxEn(UINT32 En)
{
	int value = this->ReadChannelReg(SRIO_RX_EN);
	this->RxEn = En;
	if (En)
		this->WriteChannelReg(SRIO_RX_EN, BIT_SET(value, 0));
	else
		this->WriteChannelReg(SRIO_RX_EN, BIT_CLR(value, 0));

	return SRIO_API_SUCCESS;
}

UINT32  SRIO::Save_file(volatile unsigned int *bufferold, volatile unsigned int *buffernew)
{

	RecvDataTimeTag << static_cast<int>(buffernew[0]) << ","
		<< static_cast<int>(buffernew[1]) << ","
		<< static_cast<int>(buffernew[2]) << ","
		<< static_cast<int>(buffernew[0]) - static_cast<int>(bufferold[0])
		<< std::endl;
	//printf("buffernew %d,bufferold %d,相减%d\n", buffernew[0], bufferold[0],(buffernew[0]-bufferold[0]));

	return SRIO_API_SUCCESS;
}



UINT32  SRIO::RxData_Proc()
{
	static UINT32 maxcnt = 0;
	UINT32        endcnt = 0;
	UINT32        curcnt = 0;
	UINT32        bufcnt = this->rxdma.len;

	// 超过1个包时留1个包不读，第二次读到只有1个包则全部读取。
	static bool   lastget = false;
	static UINT32 lastcnt = 0;
	bool          bof = false;

	UINT32 cw = this->ReadChannelReg(DMA_UP_CW_OFFSET);

	size_t rcnt = 0;
	if ((cw == this->rxdma.curOff) || (cw > bufcnt)) {
		MicroTimer::MicroDelay(1000);
		lastget = false;
		return 0;
	}
	UINT32 temp = 0;
	while (1)
	{
		endcnt = bufcnt - this->rxdma.curOff;
		temp = (cw + bufcnt) - (this->rxdma.curOff);
		curcnt = (temp) % (bufcnt);
		maxcnt = (std::max)(maxcnt, curcnt);
		//默认拷贝长度32字节对齐
		if (endcnt > curcnt)
		{
			rcnt = rxbuf.Push(((PUINT8)this->rxdma.usrAddr) + this->rxdma.curOff, curcnt);
		}
		else
		{
			rcnt = rxbuf.Push(((PUINT8)this->rxdma.usrAddr) + this->rxdma.curOff, endcnt);
			if (rcnt == endcnt)
			{
				rcnt += rxbuf.Push(((PUINT8)this->rxdma.usrAddr), curcnt - endcnt);
			}
		}

		if (rcnt < curcnt)
			bof = true;

		this->rxdma.curOff += (UINT32)rcnt;
		if (this->rxdma.curOff >= bufcnt)
			this->rxdma.curOff -= bufcnt;

		this->totalRecvCnt += (UINT32)rcnt;
		printf("write cr:%x\n\n", this->rxdma.curOff);
		this->WriteChannelReg(DMA_UP_CR_OFFSET, this->rxdma.curOff);
		cw = this->ReadChannelReg(DMA_UP_CW_OFFSET);
		if (cw == this->rxdma.curOff)
			break;
		if (rcnt == 0) {
			MicroTimer::MicroDelay(1000);
		}
	}
	return this->totalRecvCnt;
}

static inline BOOL is_dma_addr_valid(PUINT8 addr, PUINT8 start, PUINT8 end)
{
	return (addr >= start && addr <= end);
}
UINT32 pkt_hd_cnt = 0;

void SRIO::RecvDataPro(PUINT32 DmaAddr, UINT32 len)
{
	if (len == 0)
	{
		return;
	}
	PUINT8 data_start = NULL;
	PUINT8 data_end = NULL;
	UINT32 copy_len = 0;	//头里面的长度信息
	UINT32 data_type = 0;
	UINT32 header_type = 0;
	UINT32 saddr = 0;
	UINT32 saddr_offset = 0;
	PUINT8 buff_start = (PUINT8)DmaAddr;
	PUINT8 buff_end = (PUINT8)DmaAddr + len;
	PUINT8 current_ptr = buff_start;
	UINT32 pkt_hd_cnt = 0;
	SRIO_RX_TIMETAG RX_TIMETAG;
	UINT32	Time_Tag_Old[3] = { 0 };
	UINT32	Time_Tag_New[3] = { 0 };
	UINT32	copy_finish = 0;
	UINT32	buffer_offset = 0;
	UINT32	Recv_time_tag = 0;
	size_t	rcnt = 0;
	// 安全解析数据包，处理边界和回绕情况
	while (current_ptr + sizeof(UINT32) <= buff_end)
	{
		EnterCriticalSection(&this->lock);
		PUINT32 current_dword = (PUINT32)current_ptr;
		// 检查魔数
		if (*current_dword == 0xAAAA5555) {
			// 安全解析包头信息
			this->totalRecvCnt++;
			// 安全获取copy_len
			if (is_dma_addr_valid((PUINT8)(current_dword + 1), buff_start, buff_end)) {
				copy_len = *(current_dword + 1) & 0xffff;

			}
			//安全获取data_type
			if (is_dma_addr_valid((PUINT8)(current_dword + 1), buff_start, buff_end)) {
				data_type = (*(current_dword + 1) >> 16) & 0xf;
			}			
			//安全获取ID
			if (is_dma_addr_valid((PUINT8)(current_dword + 2), buff_start, buff_end)) {

			}
			// 安全获取TimeTag
			if (is_dma_addr_valid((PUINT8)(current_dword + 3), buff_start, buff_end)) {

				if ((pkt_hd_cnt == 0) || (pkt_hd_cnt % 5 == 0))
				{
					Time_Tag_New[0] = *(current_dword + 3);
					Time_Tag_New[1] = *(current_dword + 4);
					Time_Tag_New[2] = *(current_dword + 5);
					//Save_file(Time_Tag_Old, Time_Tag_New);
					Time_Tag_Old[0] = Time_Tag_New[0];
					Time_Tag_Old[1] = Time_Tag_New[1];
					Time_Tag_Old[2] = Time_Tag_New[2];
				}
		
				pkt_hd_cnt++;
			}
			// 安全获取saddr
			if (is_dma_addr_valid((PUINT8)(current_dword + 6), buff_start, buff_end)) {
				saddr = *(current_dword + 6);
				saddr_offset = (saddr & 0xFFFFFF);
				saddr_offset = (saddr_offset < 8) ? saddr_offset : 0;
			}
			// 安全获取SeqNo
			if (is_dma_addr_valid((PUINT8)(current_dword + 7), buff_start, buff_end)) {
			}
			// 安全获取hello data type
			if (is_dma_addr_valid((PUINT8)(current_dword + 8), buff_start, buff_end)) {

			}
			// 计算数据起始位置（跳过32字节包头 + 偏移）
			PUINT8 data_start = current_ptr + 32 + saddr_offset;

			// 检查数据起始位置是否有效
			if (!is_dma_addr_valid(data_start, buff_start, buff_end)) {
				// 数据起始位置越界，跳过这个包
				current_ptr += sizeof(UINT32);
				continue;
			}
			// 计算数据结束位置
			PUINT8 data_end = data_start + copy_len;
			
			// 处理数据拷贝
			if (data_end > buff_end) {
				// 数据包跨越当前缓冲区边界
				UINT32 first_part = buff_end - data_start;
				if (first_part > 0) {
					traceRecvStat.totalByteCnt += first_part;
					//this->RecvDataFile.write((char*)data_start, first_part);
					rcnt = rxbuf.Push(data_start, first_part);
					//printf("Writing partial packet data: %u bytes (packet truncated)\n", first_part);
				}
				second_part = copy_len - first_part;
			}
			else {
				// 完整的数据包
				//this->RecvDataFile.write((char*)data_start, copy_len);
				rcnt = rxbuf.Push(data_start, copy_len);
				//printf("Writing complete packet data: %u bytes\n", copy_len);
			}

			// 移动到下一个包位置
			UINT32 packet_total_size = 32 + copy_len;
			current_ptr += packet_total_size;
		}
		else {
			//先检查是否是上一段没写完的连续数据
			if (second_part > 0)
			{
				//this->RecvDataFile.write((char*)current_ptr, second_part);
				rcnt = rxbuf.Push(current_ptr, second_part);
				current_ptr += second_part;
				second_part = 0;
			}
			else
			{
				// 在当前指针位置向后搜索魔数
				bool found_magic = false;
				PUINT8 search_ptr = current_ptr;

				while (search_ptr <= buff_end) {
					PUINT32 search_dword = (PUINT32)search_ptr;
					if (*search_dword == 0xAAAA5555) {
						// 找到了魔数，说明前面的数据是连续数据
						found_magic = true;
						break;
					}
					search_ptr += sizeof(UINT32);
				}

				if (found_magic) {
					// 将当前指针到魔数之间的数据当作连续数据处理
					UINT32 continuous_len = search_ptr - current_ptr;
					if (continuous_len > 0) {
						//this->RecvDataFile.write((char*)current_ptr, continuous_len);
						rcnt = rxbuf.Push(current_ptr, continuous_len);
						//printf("Writing continuous data before packet: %u bytes\n", continuous_len);
					}
					current_ptr = search_ptr;
					// 继续处理找到的包
				}

				else {
					// 没有找到魔数，剩余所有数据都是连续数据
					UINT32 remaining = buff_end - current_ptr;
					if (remaining > 0)
					{
						//this->RecvDataFile.write((char*)current_ptr, remaining);
						rcnt = rxbuf.Push(current_ptr, remaining);
						//printf("Writing all remaining as continuous data: %u bytes\n", remaining);
					}
					break;
				}
			}
		}

	}

	//this->RecvDataFile.close();
}

UINT32  SRIO::SRIO_TIME_MODE_Set(UINT32 mode)
{
	switch (mode)
	{
	case 0:
		this->WriteReg(SRIO_TIME_MODE, mode);
		break;
	case 1:
		this->WriteReg(SRIO_TIME_MODE, mode);
		break;
	case 2:
		this->WriteReg(SRIO_TIME_MODE, mode);
		break;
	case 3:
		this->WriteReg(SRIO_TIME_MODE, mode);
		this->WriteReg(SRIO_TIME_CNT_EN, 1);
		break;
	}

	return SRIO_API_SUCCESS;
}

double SRIO::Get_Work_VCC()
{
	double vcc;
	UINT32 reg_value = 0;
	reg_value = this->ReadReg(WORK_VCC);
	reg_value = reg_value & 0xffff;
	double a = (double)reg_value;
	vcc = a / 65536.0 * 3;
	return vcc;
}

double SRIO::Get_Work_Temp()
{
	double temperature; 
	UINT32 reg_value = 0;
	reg_value = this->ReadReg(WORK_TEMP);
	double a = (double)reg_value;
	temperature = (a*509.314 / 65536.0) - 280.23;
	return temperature;
}

void SRIO::Update_dataAddrThread()
{
	double duration;
	while (this->threadFlag)
	{
		QueryPerformanceCounter(&this->initiator_dma.end_time);
		duration = double(this->initiator_dma.end_time.QuadPart - this->initiator_dma.start_time.QuadPart) / double(this->initiator_dma.freq.QuadPart);
		if ((duration > TIMEOUT_MS) && (this->initiator_dma_update>0))
		{
			this->WriteChannelReg(DMA_DOWN_CW_OFFSET0_INITIATOR, this->initiator_dma.curOff);
			//printf("*******write dma DMA_DOWN_CW_OFFSET0_INITIATOR:0x%x\n", this->initiator_dma.curOff);
			this->initiator_dma_update = 0;
		}
		else
		{
			MicroTimer::MicroDelay(50);
			continue;
		}
	}
}

void SRIO::PrintTimestamp(SRIO_RX_TIMETAG &newpkt, SRIO_RX_TIMETAG &oldpkt)
{
	UINT64 new_timetag_low = 0;
	UINT64 new_timetag_high = 0;
	UINT64 old_timetag_low = 0;
	UINT64 old_timetag_high = 0;
	printf("TimeTag:%u-%u-%u %u-%u-%u %3.3X.%3.3X %2.2x\n",
		(UINT32)newpkt.year,
		(UINT32)newpkt.mon,
		(UINT32)newpkt.date,
		(UINT32)newpkt.hour,
		(UINT32)newpkt.min,
		(UINT32)newpkt.sec,
		(UINT32)newpkt.ms,
		(UINT32)newpkt.us,
		(UINT32)newpkt.cnt);

	new_timetag_low = ((UINT64)newpkt.date << 56) | ((UINT64)newpkt.hour << 48) | ((UINT64)newpkt.min << 40) | ((UINT64)newpkt.sec << 32) | ((UINT64)newpkt.ms << 20) | ((UINT64)newpkt.us << 8) | (newpkt.cnt);
	new_timetag_high = ((UINT64)newpkt.year << 8) | ((UINT64)newpkt.mon);

	old_timetag_low = ((UINT64)oldpkt.date << 56) | ((UINT64)oldpkt.hour << 48) | ((UINT64)oldpkt.min << 40) | ((UINT64)oldpkt.sec << 32) | ((UINT64)oldpkt.ms << 20) | ((UINT64)oldpkt.us << 8) | (oldpkt.cnt);
	old_timetag_high = ((UINT64)oldpkt.year << 8) | ((UINT64)oldpkt.mon);
	interval = (new_timetag_low - old_timetag_low);
	printf("interval: 0x%llx%llx\n", (new_timetag_high - old_timetag_high), (new_timetag_low - old_timetag_low));
}

int SRIO::BwTestEnable()
{
	bwtestflag = true;
	if (!this->bwtestbuf.Init(3*1024*1024*1024))//3G
	{
		printf("malloc failed,bw test failed\n");
		return SRIO_ERR_MALLOC;
	};

	SRIO_MSG_INFO	  msgCfg;
	msgCfg.letter = 0;
	msgCfg.mbox = 3;

	SRIO_DS_INFO info;

	UINT8 buf[1024];
	int i = 0;
	for (i = 0; i < 1024; i++)
	{
		if (i % 0x100)
			buf[i] = i;//(UINT8)rand();
		else
			buf[i] = (i >> 8);
	}
	//nread bw test
	for (i = 0; i < 152; i++)
	{
		this->Nread(0x00, 0xFF, 0x00, buf, 0x100, TTYPE_NREAD, 0, 65535);
	}
	for (i = 0; i < 152; i++)
	{
		this->Nwrite(0x00, 0xFF, 0x00, buf, 0x100, TTYPE_NWRITE, 0, 65535);
	}
	for (i = 0; i < 152; i++)
	{
		this->Swrite(0x00, 0xFF, 0x00, buf, 0x100, FTYPE_SWRITE, 0, 65535);
	}
	for (i = 0; i < 152; i++)
	{
		this->Message(0x00, 0xFF, msgCfg, buf, 0x100, 0, 65535);
	}
	for (i = 0; i < 152; i++)
	{
		this->Datastream(0x00, 0xFF, info, buf, 0x100, 0, 65535);
	}
}

int SRIO::TXDelayTest()
{
	txdelay_test = true;
	//rxdelay_test = true;
	UINT8 buf[1024];
	int i = 0;
	for (i = 0; i < 1024; i++)
	{
		if (i % 0x100)
			buf[i] = i;
		else
			buf[i] = (i >> 8);
	}
	this->Nwrite(0x00, 0xFF, 0x00, buf, 0x100, TTYPE_NWRITE, 0, 1);
	MicroTimer::MicroDelay(5000);
	return interval;
}

int SRIO::RXDelayTest()
{
	rxdelay_test = true;
	UINT8 buf[1024];
	int i = 0;
	for (i = 0; i < 1024; i++)
	{
		if (i % 0x100)
			buf[i] = i;
		else
			buf[i] = (i >> 8);
	}
	this->Nwrite(0x00, 0xFF, 0x00, buf, 0x100, TTYPE_NWRITE, 0, 1);
	MicroTimer::MicroDelay(100000);
	return interval;
}