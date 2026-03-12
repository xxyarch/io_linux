#include "SRIO.h"
#include "../MicroDelay/MicroTimer.h"

extern SRIO_RX_TIMETAG time_tag[100];
extern 	UINT16	io_srcID[100];
extern 	UINT16	io_dstID[100];

void SRIO::AgentDbThread(void)
{
	UINT8 rpkt[4096];
	UINT16		srcId = 0;
	UINT16		dstId = 0;
	SRIO_RX_TIMETAG old_time_tag = { 0 };
	SRIO_DATA_INFO info;
	while (this->threadFlag) {

		// 从缓冲器中读取1包
		if (!db.ReadAndPop(rpkt, 18)) { // 读取失败
			//std::this_thread::yield();
			MicroTimer::MicroDelay(1000);
			continue;
		}

		// 回调
		memcpy((PUINT8)&info.TimeTag, &rpkt[0], sizeof(SRIO_RX_TIMETAG));
		PrintTimestamp(info.TimeTag, old_time_tag);
		printf("\n");
		srcId = rpkt[13] << 8 | rpkt[12];
		dstId = rpkt[15] << 8 | rpkt[14];
		SRIO_CALLBACK tempcall = dbCall;
		if (tempcall) {
			tempcall(this, &srcId, &dstId, &info, 2, &rpkt[16]);
		}
		old_time_tag = info.TimeTag;
	}
}

void SRIO::AgentIoThread(void)
{
	UINT8 rpkt[4096];
	SRIO_RX_TIMETAG info;
	UINT32		pkt_cnt = 0;
	UINT16		srcId = 0;
	UINT16		dstId = 0;
	UINT32		pkt_len = 0;
	//SRIO_MON_PKT m_pkt;
	//unsigned int cnt = 4096;
	while (this->threadFlag) {

		// 从缓冲器中读取ID信息
		if (!io.ReadAndPop((PUINT8)&rpkt, 4))
		{
			MicroTimer::MicroDelay(1000);
			continue;
		}
		srcId = rpkt[1] << 8 | rpkt[0];
		dstId = rpkt[3] << 8 | rpkt[2];

		// 从缓冲器中读取长度信息
		if (!io.ReadAndPop((PUINT8)&pkt_len, 4))
		{
			MicroTimer::MicroDelay(1000);
			continue;
		}
		if (!io.ReadAndPop(rpkt, pkt_len)) { // 读取失败
			//std::this_thread::yield();
			MicroTimer::MicroDelay(1000);
			continue;
		}
		// 回调;
		info = time_tag[pkt_cnt];

		SRIO_CALLBACK tempcall = ioCall;
		if (tempcall) {
			tempcall(this, &srcId, &dstId, &info, pkt_len, rpkt);
		}
		pkt_cnt++;
		if (pkt_cnt > 1000)
			pkt_cnt = 0;
	}
}

UINT8 SRIO::MsgPackResourceRequest()
{
	while (msgRcUse[iterRc])
	{
		if (MicroTimer::TimerCheck(msgRcTimer[iterRc])) {
			MsgPackResourceRelease(index2Key[iterRc]);
			break;
		}
		iterRc++;
	}
	msgRcUse[iterRc] = true;
	return iterRc;
}

void SRIO::MsgPackResourceRelease(UINT64 key)
{
	UINT8 index = this->mKey2Index[key];
	msgRcUse[index] = false;
	segBitMask[index] = 0;
	if (mKey2Index.count(key)) {
		this->mKey2Index.erase(key);
	}
}

void SRIO::AgentMgThread(void)
{
	SRIO_MSG_INFO info;
	UINT8 rpkt[4096];
	UINT32		pkt_cnt = 0;
	UINT16		srcId = 0;
	UINT16		dstId = 0;
	UINT32		pkt_len = 0;
	while (this->threadFlag) {

		// 从缓冲器中读取长度信息
		if (!mg.ReadAndPop((PUINT8)&pkt_len, 4))
		{
			MicroTimer::MicroDelay(1000);
			continue;
		}
		// 从缓冲器中读取ID信息
		if (!mg.ReadAndPop((PUINT8)&rpkt, 4))
		{
			MicroTimer::MicroDelay(1000);
			continue;
		}
		srcId = rpkt[1] << 8 | rpkt[0];
		dstId = rpkt[3] << 8 | rpkt[2];
		if (!mg.ReadAndPop((PUINT8)&rpkt, pkt_len)) { // 读取失败
			MicroTimer::MicroDelay(1000);
			continue;
		}
		info.mbox = this->mg_info.mbox;
		info.letter = this->mg_info.letter;

		SRIO_CALLBACK tempcall = mgCall;
		if (tempcall) {
			tempcall(this, &srcId, &dstId, &info, pkt_len, rpkt);
		}
		pkt_cnt++;
		if (pkt_cnt > 1000)
			pkt_cnt = 0;
	}
}

void SRIO::AgentNrThread(void)
{
	SRIO_IO_INFO info;
	UINT32        len;
	UINT8       data[4096];
	SRIO_HEADER		hello_hd;

	while (this->threadFlag) {
		//读取该有效数据包长度
		if (!nr.ReadAndPop((PUINT8)&len, 4))
		{
			MicroTimer::MicroDelay(1000);
			continue;
		}
		//读取该数据包hello header
		if (!nr.ReadAndPop((PUINT8)&hello_hd, sizeof(SRIO_HEADER)))
		{
			nr.WaitUntil(5);
			continue;
		}
		//按长度取数
		if (!nr.ReadAndPop(data, len))
		{ // 读取失败
		  //std::this_thread::yield();
		  //MicroTimer::MicroDelay(1000);
			nr.WaitUntil(5);
			continue;
		}
		info.ftype = hello_hd.com.ftype;
		info.ttype = hello_hd.com.ttype;
		info.crf = hello_hd.com.crf;
		info.prio = hello_hd.com.prio;
		if (len != 0)
		{
			SRIO_CALLBACK tempcall = mgCall;
			if (tempcall) {
				tempcall(this, 0, 0,  &info, len, data);
			}
		}
	}
}

void SRIO::AgentNwThread(void)
{
	SRIO_IO_INFO info;
	UINT32        len;
	SRIO_HEADER		hello_hd;
	UINT8       data[4096];

	while (this->threadFlag) {
		//读取该有效数据包长度
		if (!nw.ReadAndPop((PUINT8)&len, 4))
		{
			MicroTimer::MicroDelay(1000);
			continue;
		}
		//读取该数据包hello header
		if (!nw.ReadAndPop((PUINT8)&hello_hd, sizeof(SRIO_HEADER)))
		{
			MicroTimer::MicroDelay(1000);
			continue;
		}
		//按长度取数
		if (!nw.ReadAndPop(data, len))
		{ // 读取失败
		  //std::this_thread::yield();
			MicroTimer::MicroDelay(1000);
			continue;
		}
		info.ftype = hello_hd.com.ftype;
		info.ttype = hello_hd.com.ttype;
		info.crf = hello_hd.com.crf;
		info.prio = hello_hd.com.prio;
		if (len != 0)
		{
			SRIO_CALLBACK tempcall = mgCall;
			if (tempcall) {
				tempcall(this, 0, 0, &info, len, data);
			}
		}
	}
}

void SRIO::AgentNwRThread(void)
{
	SRIO_IO_INFO info;
	UINT32        len;
	UINT8       data[4096];
	SRIO_HEADER		hello_hd;
	while (this->threadFlag) 
	{
		//读取该有效数据包长度
		if (!nwr.ReadAndPop((PUINT8)&len, 4))
		{ 
			MicroTimer::MicroDelay(1000);
			continue;
		}
		//读取该数据包hello header
		if (!nwr.ReadAndPop((PUINT8)&hello_hd, sizeof(SRIO_HEADER)))
		{
			MicroTimer::MicroDelay(1000);
			continue;
		}
		//按长度取数
		if (!nwr.ReadAndPop(data, len))
		{ // 读取失败
		  //std::this_thread::yield();
			MicroTimer::MicroDelay(1000);
			continue;
		}
		info.ftype = hello_hd.com.ftype;
		info.ttype = hello_hd.com.ttype;
		info.crf = hello_hd.com.crf;
		info.prio = hello_hd.com.prio;
		if (len!=0)
		{
			SRIO_CALLBACK tempcall = mgCall;
			if (tempcall) {
				tempcall(this, 0, 0,  &info, len, data);
			}
		}
	}
}

UINT8 SRIO::DsPackResourceRequest()
{
	while (dsRcUse[dsIterRc]){
		if (MicroTimer::TimerCheck(dsRcTimer[dsIterRc])) {
			DsPackResourceRelease(dsIndex2Key[dsIterRc]);
			break;
		}
		dsIterRc++;
	}
	dsRcUse[dsIterRc] = true;
	return dsIterRc;
}

void  SRIO::DsPackResourceRelease(UINT64 key)
{
	if (dsKey2Index.count(key)) {
		UINT8 index = this->dsKey2Index[key];
		dsRcUse[index] = false;
		dsOffset[index] = 0;
		this->dsKey2Index.erase(key);
	}
}

void SRIO::AgentDsThread(void)
{
	SRIO_RX_PKT  rpkt;
	SRIO_DS_INFO info;
	UINT32       len;

	while (this->threadFlag) {
		// 从缓冲器中读取1包
		if (!ds.ReadAndPop((PUINT8)&rpkt, 1)) { // 读取失败
			//std::this_thread::yield();
			MicroTimer::MicroDelay(1000);
			continue;
		}

		UINT64 key =
			(((UINT64)rpkt.dstId) << 48) |
			(((UINT64)rpkt.srcId) << 32) |
			(rpkt.hd.datastream.cos)<<16;

		if ((rpkt.hd.datastream.SERxOP & DS_SERXOP_START) &&
			(rpkt.hd.datastream.SERxOP & DS_SERXOP_END)) { // 单包消息直接push给用户

			len = rpkt.data_len-8; //单包没有长度，不能用HD里面的长度
			info.stream = rpkt.hd.datastream.streamID;
			info.cos = rpkt.hd.datastream.cos;
			info.crf = rpkt.hd.datastream.crf;
			info.prio = rpkt.hd.datastream.prio;

			if (this->dsKey2Index.count(key)){
				DsPackResourceRelease(key);
			}

			SRIO_CALLBACK tempcall = dsCall;
			if (tempcall) {
				tempcall(this, 0, 0, &info, len, (PUINT8)rpkt.data);
			}
			continue;
		}
		else if(rpkt.hd.datastream.SERxOP & DS_SERXOP_START){
			if (this->dsKey2Index.count(key)) {
				DsPackResourceRelease(key);
			}
			UINT8 idx =	DsPackResourceRequest();
			this->dsKey2Index[key] = idx;
			this->dsIndex2Key[idx] = key;
			this->dsRcTimer[idx] = MicroTimer::TimerSet(3000000);
			this->dsInfo[idx].stream = rpkt.hd.datastream.streamID;
			this->dsInfo[idx].cos = rpkt.hd.datastream.cos;
			this->dsInfo[idx].crf = rpkt.hd.datastream.crf;
			this->dsInfo[idx].prio = rpkt.hd.datastream.prio;
			// 第一包没有长度

			UINT32 cursize = rpkt.data_len - 8;
			memcpy(this->dsData[idx], rpkt.data, cursize);
			this->dsOffset[idx] = cursize;

			continue;
		}
		else if (rpkt.hd.datastream.SERxOP & DS_SERXOP_END) {
			if (!this->dsKey2Index.count(key)) {
				continue;
			}
			UINT8 idx = this->dsKey2Index[key];
			UINT32 cursize = rpkt.data_len - 8;

			if ((this->dsOffset[idx] + cursize) > 0x10000) { // 遇到错误
				DsPackResourceRelease(key);
				continue;
			}

			memcpy(this->dsData[idx] + this->dsOffset[idx], rpkt.data, cursize);
			this->dsOffset[idx] += cursize;
			len = (rpkt.hd.datastream.len);

			SRIO_CALLBACK tempcall = dsCall;
			if (tempcall) {
				tempcall(this, 0, 0, &info, len, this->dsData[idx]);
			}
			DsPackResourceRelease(key);

			continue;
		}
		else{
			if (!this->dsKey2Index.count(key)) {
				continue;
			}
			UINT8 idx = this->dsKey2Index[key];
			UINT32 cursize = rpkt.data_len - 8;

			if ((this->dsOffset[idx] + cursize) > 0x10000) { // 遇到错误
				DsPackResourceRelease(key);
				continue;
			}

			memcpy(this->dsData[idx] + this->dsOffset[idx], rpkt.data, cursize);
			this->dsOffset[idx] += cursize;
		}
	}
}

INT32  SRIO::MmapRmt2LocRead(UINT16 id, UINT64 addr, PVOID buf, UINT32 size)
{
	if ((addr + size) > 0x400000000)
		return SRIO_ERR_PARAM;

	addr |= (((UINT64)id) << 34);

	if (this->agentMem.memcpy_out(buf, addr, size))
		return SRIO_API_SUCCESS;
	else 
		return SRIO_ERR_PARAM;

}

INT32 SRIO::MmapRmt2LocWrite(UINT16 id, UINT64 addr, PVOID buf, UINT32 size)
{
	if((addr+size) > 0x400000000)
		return SRIO_ERR_PARAM;

	addr |= (((UINT64)id) << 34);

	if (this->agentMem.memcpy_in(addr, buf, size))
		return SRIO_API_SUCCESS;
	else
		return SRIO_ERR_MALLOC;
}

