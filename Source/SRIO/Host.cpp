#include "SRIO.h"
#include "../MicroDelay/MicroTimer.h"

extern UINT8 bufferA[1024 * 1024];
extern int NRead_Len;
extern HANDLE	data_arrived_event;
UINT8 SRIO::RequestSrcTid()
{
	UINT8 curTid;
	bool exp = false;
	do {
		curTid = this->srcTid++;
	} while (!this->tidUse[curTid].compare_exchange_weak(exp, true));
	this->tidSts[curTid] = false;

	return curTid;
}

void SRIO::ReleaseSrcTid(UINT8 tid)
{
	this->tidSts[tid] = false;
	this->tidUse[tid] = false;
}

bool SRIO::CheckTidStatus(UINT8 tid)
{
	return this->tidSts[tid];
}

INT32 SRIO::DoorbellSend(UINT16 srcid, UINT16 dstid, UINT16 info, UINT32 ctrl, UINT32 gap, UINT32 repeat, UINT32 usWait)
{
	SRIO_TX_INITIATOR_PKT pkt;
	UINT32	DB_Src_ID = 0;
	UINT32	DB_Dest_ID = 0;
	UINT32	DB_Data = 0;
	UINT32	DB_DBL_ID = 0;
	UINT32	DB_Req_Cnt = 0;
	UINT32	DB_FIFO = 0;
	UINT8 curTid = 0;
	int i = 0;
	memset(&pkt, 0, sizeof(SRIO_TX_INITIATOR_PKT));

	pkt.SOF_mesg = 0xAAAA5555;
	pkt.Prio = 0;
	pkt.srcId = srcid;
	pkt.dstId = dstid;
	pkt.Nread_Len = 1;
	pkt.Num_Of_Data = repeat;
	pkt.gap = gap * 1000 / 3;;

	if (this->passthrough)
	{
		pkt.data_len = 8;
		pkt.Addr = 0;
		pkt.data_type = DataType_Passthrough;
		pkt.hd.doorbell.srctid = curTid;
		pkt.hd.doorbell.info = info;
		pkt.hd.doorbell.crf = CTRL_GET_CRF(ctrl);
		pkt.hd.doorbell.ftype = FTYPE_DB;
		pkt.hd.doorbell.prio = CTRL_GET_PRIO(ctrl);
	}
	else
	{
		pkt.data_len = 0;
		pkt.Addr = info<<16;	//doorbell info
		pkt.data_type = DataType_DoorBell;
	}
	this->Send_INITIATOR_Packet(&pkt, 1, NULL, 0);//db都是短包，不要超时再更新，自己手动更新一下
	//this->Send_INITIATOR_Packet(&pkt, 1);//db都是短包，不要超时再更新，自己手动更新一下
	this->WriteChannelReg(DMA_DOWN_CW_OFFSET0_INITIATOR, this->initiator_dma.curOff);
	this->initiator_dma_update = 0;
	this->treqDbSendCnt++;

	return SRIO_API_SUCCESS;
}

// 根据起始地址和长度计算下一个SRIO包需要读或者写的长度
UINT32 SizePaser(UINT64 saddr, UINT32 size) {
	UINT64 eaddr = saddr + size;
	bool   sbd = (saddr & 7) ? false : true;  // 起始地址是否在边界上
	bool   ebd = (eaddr & 7) ? false : true;  // 结束地址是否在边界上
	bool   seg = (eaddr >= ((saddr & ((1ULL << 34) - 8)) + 8)) ? false : true; // 起始和结束在一个8字节对齐边界内

	if (size == 0) {
		return 0;
	}

	if (sbd) {
		for (UINT32 i = 0x100; i != 0x4; i >>= 1){
			if (size >= i)
				return i;
		}
		return size;
	}

	if (!seg) { // 起始地址不在边界上，且起始和结束不在一个8字节边界片区内
		return (8 - (saddr & 7));
	}

	// 起始地址不在边界上，且起始和结束在一个8字节边界片区内
	if (saddr & 1)
		return 1;
	else
		return (size >= 2) ? 2 : 1;
}

INT32 SRIO::Nread(UINT16 srcid, UINT16 dstid, UINT64 destAddr, PVOID buf, UINT32 size, UINT32 ctrl, UINT32 gap, UINT32 repeat, UINT32 usWait)
{
	SRIO_TX_INITIATOR_PKT pkt;
	SRIO_TX_TARGET_PKT tpkt;
	UINT64 saddr = destAddr;
	UINT64 eaddr = saddr + size;
	UINT64 total_read_rsp = 6;//4字节ID+2字节长度
	UINT32	NR_Src_ID = 0;
	UINT32	NR_Dest_ID = 0;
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
	UINT32  NR_FIFO_Empty = 0;
	if((saddr >= (1ULL << 34)) ||
		(eaddr > (1ULL << 34)) ||
		(size > 0x2000) ||   // 单次发送不超过8KB
		(buf  == nullptr)){
		return SRIO_ERR_PARAM;
	}
	if (size == 0)
		return SRIO_API_SUCCESS;
	NRead_Len = size;
	switch (CTRL_GET_TTYPE(ctrl)){
	case TTYPE_NREAD       :
		break;
	case TTYPE_ATOMIC_INC  : // 这四种原子操作只支持1、2、4三种长度
	case TTYPE_ATOMIC_DEC  :
	case TTYPE_ATOMIC_SET  :
	case TTYPE_ATOMIC_CLR  :
		if ((size == 1))
			break;
		if ((size == 2) && ((destAddr & 1) == 0))
			break;
		if ((size == 4) && ((destAddr & 3) == 0))
			break;

		return SRIO_ERR_PARAM;
	default:
		return SRIO_ERR_PARAM;
	}
	memset(&pkt, 0, sizeof(SRIO_TX_INITIATOR_PKT));
	pkt.SOF_mesg = 0xAAAA5555;
	pkt.data_len = 0;
	pkt.Prio = 0;
	pkt.srcId = srcid;
	pkt.dstId = dstid;
	pkt.Nread_Len = size;
	pkt.Num_Of_Data = repeat;
	pkt.gap = gap * 1000 / 3;
	pkt.data_type = DataType_NREAD;

	pkt.Addr = saddr;
	this->payload_len = 0;
	this->Send_INITIATOR_Packet(&pkt, 1, NULL, 0);
	this->WriteChannelReg(DMA_DOWN_CW_OFFSET0_INITIATOR, this->initiator_dma.curOff);//nr请求包都是短包，不要超时再更新，自己手动更新一下
	//this->Send_INITIATOR_Packet(&pkt, 1);
	INT32  status = SRIO_API_SUCCESS;
	bool reset_timer = 1;
	UINT64 timer = 0;
	UINT32 j = 0;
#if 0	
	while (true)
	{
		if (!this->irq_nread.load(std::memory_order_acquire))
		{
			MicroTimer::MicroDelay(1);
			continue;
		}
		this->irq_nread = false;
		this->irq_nread.store(std::memory_order_release);
		if (reset_timer)
		{
			timer = MicroTimer::TimerSet(5000000);
			reset_timer = 0;
		}
		//回复需用TARGET下行格式
		memset(&tpkt, 0, sizeof(SRIO_TX_TARGET_PKT));
		NR_FIFO = this->ReadChannelReg(TARGET_NR_FIFO_STATUS);
		NR_Req_Cnt = (NR_FIFO >> 16) & 0xFF;
		if (NR_FIFO == 0xffffffff)
		{
			printf("before:NR_FIFO:0x%x,NR_Req_Cnt:0x%x\n", NR_FIFO, NR_Req_Cnt);
			//MicroTimer::MicroDelay(1000);
			NR_FIFO = this->ReadChannelReg(TARGET_NR_FIFO_STATUS);
			NR_Req_Cnt = (NR_FIFO >> 16) & 0xFF;
			printf("after:NR_FIFO:0x%x,NR_Req_Cnt:0x%x\n", NR_FIFO, NR_Req_Cnt);
		}

		if (NR_FIFO != 0xffffffff)
		{
			for (j = 0; j < NR_Req_Cnt; j++)
			{
				NR_ID = this->ReadChannelReg(TARGET_NR_ID);
				NR_Src_ID = NR_ID & 0xFFFF;
				NR_Dest_ID = (NR_ID >> 16) & 0xFFFF;
				NR_LPTA = this->ReadChannelReg(TARGET_NR_L_P_T_A);
				NR_Addr_L = this->ReadChannelReg(TARGET_NR_ADDR_L);
				NR_Addr_H = (NR_LPTA & 3) << 32;
				NR_Addr = NR_Addr_H + NR_Addr_L;
				NR_Src_TID = (NR_LPTA >> 2) & 0xFF;
				NR_Prio = (NR_LPTA >> 10) & 0x3;
				NR_Len = (NR_LPTA >> 12) & 0x1FF;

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
				this->Nr_Cur_Tid = NR_Src_TID;
				this->payload_len = NR_Len + 8;
				this->agentMem.memcpy_out(tpkt.data, NR_Addr, NR_Len);
				this->treqNRSendCnt++;
				this->Send_TARGET_Packet(&tpkt, 1);
				total_read_rsp += NR_Len;

			}
		}
		//这里加6只作为测试阶段使用，发布版本只需要提供数据，所以不加6
	    if ((total_read_rsp == (size+6)) &&nr_resp)
		{
			memcpy((PUINT8)buf, bufferA, total_read_rsp);
			//memset(bufferA, 0, sizeof(bufferA));
			nr_resp = false;
			reset_timer = 1;
			break;
		}
		else
		{
			if (MicroTimer::TimerCheck(timer)) {
				status = SRIO_ERR_WAIT_TIMEOUT;
				break;
			}
			MicroTimer::MicroDelay(10);
		}
	}
#endif

	while (true)
	{
		status = WaitForSingleObject(data_arrived_event, 20000);
		if (status == WAIT_OBJECT_0)
		{
			this->treqNrRecvCnt++;
			memcpy((PUINT8)buf, bufferA, size+6);//+6是包里多的ID和长度信息
			status = SRIO_API_SUCCESS;
			break;
		}
		else if (status = WAIT_TIMEOUT)
		{
			status = SRIO_ERR_WAIT_TIMEOUT;
			break;
		}
	}

	return status;
}

INT32 SRIO::Nwrite(UINT16 srcid, UINT16 dstid, UINT64 destAddr, PVOID buf, UINT32 size, UINT32 ctrl, UINT32 gap, UINT32 repeat, UINT32 usWait)
{
	SRIO_TX_INITIATOR_PKT pkt;
	UINT64 saddr = destAddr;
	UINT64 eaddr = saddr + size;
	this->NRSrioAddr = saddr;
	bool   bAtomic = false; // 是否是原子操作
	if ((saddr >= (1ULL << 34)) ||
		(eaddr > (1ULL << 34)) ||
		(size > 0x2000) ||   // 单次写不超过8KB
		(buf == nullptr)) {
		return SRIO_ERR_PARAM;
	}

	if (size == 0)
		return SRIO_API_SUCCESS;

	switch (CTRL_GET_TTYPE(ctrl)) {
	case TTYPE_NWRITE:
	case TTYPE_NWRITE_R:
		break;

	case TTYPE_ATOMIC_SWAP:
	case TTYPE_ATOMIC_TEST:
		bAtomic = true;
		if ((size == 1))
			break;
		if ((size == 2) && ((destAddr & 1) == 0))
			break;
		if ((size == 4) && ((destAddr & 3) == 0))
			break;
		return SRIO_ERR_PARAM;

	case TTYPE_ATOMIC_COMP:
		bAtomic = true;
		if (size == 16)
			break;
		else
			return SRIO_ERR_PARAM;

	default:
		return SRIO_ERR_PARAM;
	}
	UINT32 tempSize = size;
	UINT32 curSize = 0; // 本次发送长度
	UINT32 count = 0;   // 本次发送拆分的包数
	UINT8  transID = RequestSrcTid();
	memset(&pkt, 0, sizeof(SRIO_TX_INITIATOR_PKT));
	if (this->passthrough)
	{
		pkt.SOF_mesg = 0xAAAA5555;
		pkt.Prio = 0;
		pkt.srcId = srcid;
		pkt.dstId = dstid;
		pkt.Nread_Len = 1;
		pkt.Num_Of_Data = repeat;
		pkt.gap = gap * 1000 / 3;
		pkt.Addr = 0;
		pkt.data_type = DataType_Passthrough;
		pkt.hd.nwrite.crf = CTRL_GET_CRF(ctrl);
		pkt.hd.nwrite.prio = CTRL_GET_PRIO(ctrl);
		pkt.hd.nwrite.ttype = ctrl;
		pkt.hd.nwrite.ftype = FTYPE_NWRITE;
		while (tempSize != 0)
		{
			curSize = SizePaser(saddr, tempSize);

			if (curSize == tempSize) { // 最后一包用Nwrite_R发送
									   //printf("Nwrite_R\n");
				pkt.hd.nwrite.ttype = CTRL_GET_TTYPE(ctrl);
			}
			pkt.hd.nwrite.srctid = transID;
			pkt.hd.nwrite.addr = this->NRSrioAddr;
			pkt.hd.nwrite.size = curSize - 1;
			pkt.data_len = 8 + ((curSize & 7) ? ((curSize & 0xFFF8) + 8) : curSize);
			this->payload_len = curSize;
			this->Send_INITIATOR_Packet(&pkt, 1, ((PUINT8)buf + (size - tempSize)), curSize);
			count++;
			saddr += curSize;
			this->NRSrioAddr = saddr;
			tempSize -= curSize;
			this->treqNWSendCnt++;
		}
	}
	else
	{
		pkt.SOF_mesg = 0xAAAA5555;
		pkt.Prio = 0;
		pkt.srcId = srcid;
		pkt.dstId = dstid;
		pkt.Nread_Len = 1;
		pkt.Num_Of_Data = repeat;
		pkt.gap = gap * 1000 / 3;;
		pkt.data_type = (ctrl== TTYPE_NWRITE? DataType_NWRITE: DataType_NWRITE_R);
		pkt.Addr = destAddr;
		pkt.data_len = size;
		//this->agentMem.memcpy_out((PUCHAR)&pkt.hd, pkt.Addr, size);
		this->payload_len = size;
		this->Send_INITIATOR_Packet(&pkt, 1, (PUINT8)buf, size);

		this->treqNWSendCnt++;
	}

	if(ctrl==TTYPE_NWRITE_R)
		this->treqNWRSendCnt++;
	if (CTRL_GET_TTYPE(ctrl) == TTYPE_NWRITE) {
		ReleaseSrcTid(transID);
		return SRIO_API_SUCCESS;
	}
	else {
		this->nod_resp_tag++;
		if (!bAtomic) {
			if (!wait_resp_flag) {
				ReleaseSrcTid(transID);
				return SRIO_API_SUCCESS;
			}
		}
	}

	if (bAtomic)
		memcpy(buf, respPkt[transID].data + (destAddr & 7), size);

	ReleaseSrcTid(transID);
	return SRIO_API_SUCCESS;
}
INT32 SRIO::Swrite(UINT16 srcid, UINT16 dstid, UINT64 destAddr, PVOID buf, UINT32 size, UINT32 ctrl, UINT32 gap, UINT32 repeat, UINT32 usWait)
{
	SRIO_TX_INITIATOR_PKT pkt;
	UINT64 saddr = destAddr;
	UINT64 eaddr = saddr + size;

	if ((saddr >= (1ULL << 34)) ||
		(eaddr >  (1ULL << 34)) ||
		(size > 0x2000) ||      // 单次写不超过8KB
		((saddr & 7) != 0) ||     // Swrite起始地址必须边界8字节对齐
		(buf == nullptr)) {
		return SRIO_ERR_PARAM;
	}
	if (size == 0)
		return SRIO_API_SUCCESS;
	memset(&pkt, 0, sizeof(SRIO_TX_INITIATOR_PKT));
	if (this->passthrough)
	{
		pkt.SOF_mesg = 0xAAAA5555;
		pkt.Prio = 0;
		pkt.srcId = srcid;
		pkt.dstId = dstid;
		pkt.Nread_Len = 1;
		pkt.Num_Of_Data = repeat;
		pkt.gap = gap * 1000 / 3;;
		pkt.data_type = DataType_Passthrough;
		pkt.hd.swrite.crf = CTRL_GET_CRF(ctrl);
		pkt.hd.swrite.prio = CTRL_GET_PRIO(ctrl);
		pkt.hd.swrite.ftype = FTYPE_SWRITE;
	}
	else
	{
		pkt.SOF_mesg = 0xAAAA5555;
		pkt.Prio = 0;
		pkt.srcId = srcid;
		pkt.dstId = dstid;
		pkt.Nread_Len = 1;
		pkt.Num_Of_Data = repeat;
		pkt.gap = gap * 1000 / 3;;
		pkt.data_type = DataType_SWRITE;
	}
	UINT32 tempSize = size;
	PUINT8 tempbuf = (PUINT8)buf;
	UINT32 curSize = 0; // 本次发送长度
	UINT32 count = 0;   // 本次发送拆分的包数
	UINT8  transID = RequestSrcTid();

	if (this->passthrough)
	{
		while (tempSize != 0) {
			curSize = SizePaser(saddr, tempSize);

			if ((curSize == tempSize) && (CTRL_GET_TTYPE(ctrl) == TTYPE_NWRITE_R)) { // 最后一包用Nwrite_R发送
				pkt.hd.nwrite.ttype = TTYPE_NWRITE_R;
				pkt.hd.nwrite.ftype = FTYPE_NWRITE;
				pkt.hd.nwrite.srctid = transID;
			}
			pkt.hd.swrite.addr = saddr;
			pkt.hd.swrite.size = curSize - 1;
			pkt.data_len = 8 + ((curSize & 7) ? ((curSize & 0xFFF8) + 8) : curSize);
			this->payload_len = curSize;
			//memcpy(pkt.data, ((PUINT8)buf) + (size - tempSize), curSize);
			this->Send_INITIATOR_Packet(&pkt, 1, ((PUINT8)buf + (size - tempSize)), curSize);

			count++;
			saddr += curSize;
			tempSize -= curSize;
			this->treqSWSendCnt++;
		}
	}
	else
	{
		pkt.Addr = saddr;
		pkt.data_len = size;//((curSize & 7) ? ((curSize & 0xFFF8) + 8) : curSize);
		this->payload_len = size;
		this->Send_INITIATOR_Packet(&pkt, 1, ((PUINT8)buf + pkt.Addr), size);
		this->treqSWSendCnt++;
		this->SwSendPktCnt++;
		//this->agentMem.memcpy_out((PUCHAR)&pkt.hd, pkt.Addr, curSize);
	}

	if (!(CTRL_GET_TTYPE(ctrl) == TTYPE_NWRITE_R)) {
		ReleaseSrcTid(transID);
		return SRIO_API_SUCCESS;
	}
	else {
		this->nod_resp_tag++;
		if (!wait_resp_flag) {
			ReleaseSrcTid(transID);
			return SRIO_API_SUCCESS;
		}
	}

	UINT64 timer = MicroTimer::TimerSet(usWait);
	while (true) {
		if (CheckTidStatus(transID)) {
			ReleaseSrcTid(transID);
			break;
		}

		if (MicroTimer::TimerCheck(timer)) {
			ReleaseSrcTid(transID);
			return SRIO_ERR_WAIT_TIMEOUT;
		}
		else {
			MicroTimer::MicroDelay(10);
		}
	}
	return SRIO_API_SUCCESS;
}
INT32 SRIO::Message(UINT16 srcid, UINT16 dstid, SRIO_MSG_INFO &msgCfg, PVOID buf, UINT32 size, UINT32 gap, UINT32 repeat, UINT32 usWait)
{
	SRIO_TX_INITIATOR_PKT pkt;
	UINT32 count = 0;   // 拆分的包数
	UINT32 ssize = 0;   // 标准长度
	UINT32 lsize = 0;   // 最后一包长度
	UINT8 target_info;
	INT32 status = SRIO_API_SUCCESS;

	if( (msgCfg.mbox >= 64) ||
		(msgCfg.letter >= 4)  ||
		(buf == nullptr)) {
		return SRIO_ERR_PARAM;
	}
	if (size == 0)
		return SRIO_API_SUCCESS;

	memset(&pkt, 0, sizeof(SRIO_TX_INITIATOR_PKT));
	pkt.SOF_mesg = 0xAAAA5555;
	pkt.Prio = 0;
	pkt.srcId = srcid;
	pkt.dstId = dstid;
	pkt.Nread_Len = 1;
	pkt.Num_Of_Data = repeat;
	pkt.gap = gap * 1000 / 3;;

	std::unique_lock<std::mutex> umtxQueue(this->mtxMsg[msgCfg.mbox & 3][msgCfg.letter]); // 互斥锁
	if (this->passthrough)
	{
		pkt.Addr = 0;
		pkt.data_type = DataType_Passthrough;
		pkt.hd.msg.crf = msgCfg.crf & 1;
		pkt.hd.msg.prio = msgCfg.prio % 3;
		pkt.hd.msg.ftype = FTYPE_MSG;
		pkt.hd.msg.mailbox = msgCfg.mbox;
		pkt.hd.msg.ltr = msgCfg.letter;
		if (!MsgSizeParser(size, count, ssize, lsize))
			return SRIO_ERR_PARAM;

		if ((msgCfg.mbox >= 4) && (count != 1)) {  // 4~63信箱单次最多只能发一包
			return SRIO_ERR_PARAM;
		}

		if (msgCfg.mbox >= 4)
			target_info = (msgCfg.letter << 6) | ((msgCfg.mbox & 3) << 4) | (msgCfg.mbox >> 2);
		else
			target_info = (msgCfg.letter << 6) | ((msgCfg.mbox & 3) << 4);

		pkt.hd.msg.msglen = count - 1;

		for (UINT8 i = 0; i < count; i++) {
			this->msgtag[target_info | i] = false;

			if (i != pkt.hd.msg.msglen) {
				pkt.hd.msg.size = ssize - 1;
				pkt.data_len = 8 + ssize;
				this->payload_len = ssize;
				//memcpy(pkt.data, ((char *)buf) + (i * ssize), ssize);
				this->Send_INITIATOR_Packet(&pkt, 1, ((PUINT8)buf + (i * ssize)), ssize);
			}
			else {
				pkt.hd.msg.size = lsize - 1;
				pkt.data_len = 8 + lsize;
				this->payload_len = lsize;
				//memcpy(pkt.data, ((char *)buf) + (i * ssize), lsize);
				this->Send_INITIATOR_Packet(&pkt, 1, ((PUINT8)buf + (i * ssize)), lsize);
			}
			pkt.hd.msg.msgseg = i;
			//this->Send_INITIATOR_Packet(&pkt, 1);
		}
	}
	else
	{
		pkt.data_type = DataType_Message;
		pkt.Addr = (msgCfg.mbox << 4) | msgCfg.letter;
		pkt.data_len = size;
		this->payload_len = size;
#if 0
		memcpy((PUINT8)&pkt.hd.value, (PUINT8)buf, sizeof(SRIO_HEADER));
		if (size > sizeof(SRIO_HEADER))
		{
			memcpy(pkt.data, ((PUINT8)buf + sizeof(SRIO_HEADER)), (size - sizeof(SRIO_HEADER)));
		}
		this->Send_INITIATOR_Packet(&pkt, 1);
#else
		this->Send_INITIATOR_Packet(&pkt, 1, (PUINT8)buf, size);
#endif
	}
	this->treqMgSendCnt++;

	return status;
}

bool  SRIO::MsgSizeParser(UINT32 size, UINT32 &count, UINT32 &sszie, UINT32 &lsize)
{
	if ((size > 0x1000) || (size == 0))
		return false;

	if (size & 7)
		return false;

	UINT32 low_bit[2]; // size的二进制为1的最低位和次低位
	INT32 isize = size;

	low_bit[0] = isize & (-isize);
	isize = size & (~low_bit[0]);
	low_bit[1] = isize & (-isize);

	lsize = (low_bit[0] > 0x100) ? 0x100 : low_bit[0];

	if (low_bit[1] == 0) { // 没有次低位
		sszie = lsize;
		count = size / lsize;
		return true;
	}

	sszie = (low_bit[1] > 0x100) ? 0x100 : low_bit[1];
	count = ((size - lsize) / sszie) + 1;
	if (count > 16) {
		return false;
	}
	return true;
}

INT32 SRIO::Datastream(UINT16 srcid, UINT16 dstid, SRIO_DS_INFO &cfg, PVOID pBuffer, UINT32 size, UINT32  gap, UINT32  repeat)
{
	SRIO_TX_INITIATOR_PKT pkt;
	UINT32      count = 0;   // 包计数
	UINT32      curSize = 0; // 当前包长度
	UINT32      tempSize = size;

	if ((pBuffer == nullptr) || (size == 0) || (size > 0x10000)) {
		return SRIO_ERR_PARAM;
	}
	const UINT32 MAX_PAYLOAD_SIZE = 256;  // 此参数应该从配置空间中读取

	memset(&pkt, 0, sizeof(SRIO_TX_INITIATOR_PKT));
	pkt.SOF_mesg = 0xAAAA5555;
	pkt.Prio = 0;
	pkt.srcId = srcid;
	pkt.dstId = dstid;
	pkt.Nread_Len = 1;
	pkt.Num_Of_Data = repeat;
	pkt.gap = gap * 1000 / 3;;
	pkt.Addr = 0;
	if (this->passthrough)	//透传由PC组包，否则指定数据类型由FPGA组包
	{
		pkt.data_type = DataType_Passthrough;
		pkt.hd.datastream.len = size;
		pkt.hd.datastream.streamID = cfg.stream;
		pkt.hd.datastream.cos = cfg.cos;
		pkt.hd.datastream.crf = cfg.crf & 0x1;
		pkt.hd.datastream.prio = cfg.prio & 0x3;
		pkt.hd.datastream.ftype = FTYPE_DATASTREAM;
		tempSize = tempSize ? tempSize : 0x10000;
		tempSize = (tempSize & 7) ? ((tempSize & 0x1FFF8) + 8) : tempSize;
		while (tempSize != 0) {
			pkt.hd.datastream.SERxOP = 0;  // 清0
			curSize = std::min(tempSize, MAX_PAYLOAD_SIZE);

			if (tempSize == size) { // 第一包
				pkt.hd.datastream.SERxOP |= DS_SERXOP_START;
			}

			if (curSize == tempSize) { // 最后一包
				pkt.hd.datastream.SERxOP |= DS_SERXOP_END;

				if (size & 0x2)pkt.hd.datastream.SERxOP = DS_SERXOP_ODD;
				if (size & 0x1)pkt.hd.datastream.SERxOP = DS_SERXOP_PAD;
			}
			pkt.data_len = (curSize & 0x7) ? ((curSize & 0xFFFFFFF8) + 16) : curSize + 8;
			this->payload_len = curSize;
			this->Send_INITIATOR_Packet(&pkt, 1, ((PUINT8)pBuffer + pkt.Addr), size);
			count++;
			tempSize -= curSize;
			this->treqDsSendCnt++;
		}
	}
	else
	{
		pkt.data_type = DataType_DataStream;
		pkt.data_len = size;
		this->payload_len = size;
		this->Send_INITIATOR_Packet(&pkt, 1, ((PUINT8)pBuffer + pkt.Addr), size);
		this->treqDsSendCnt++;
	}
	return SRIO_API_SUCCESS;
}
