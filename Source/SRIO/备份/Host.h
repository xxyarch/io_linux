#ifndef __SRIO_HOST_H
#define __SRIO_HOST_H

#include <stdio.h>
#include <stdarg.h>
#include <atomic>
#include <thread>
#include "SRIO.h"

class HOST
{
public:
	HOST();
	~HOST();

private:
	SRIO                       *srio;
	UINT16                      hostID;     ///< 当前对象的HOST ID
	
	/////////////////////////////////////////////////////////////////////////////////
	// IO 功能
	// Tid是门铃、Nwrite_R、Nread公用，每个等待响应独占ID；
	std::atomic<UINT8>          srcTid;
	std::atomic<bool>           tidUse[256]; ///< SRIO 事务ID号是否占用
	std::atomic<bool>           tidSts[256]; ///< SRIO 事务ID是否响应
	SRIO_RX_PKT                 respPkt[256];

	// 申请一个未被占用的TID
	UINT8 RequestSrcTid();
	void  ReleaseSrcTid(UINT8 tid);
	bool  CheckTidStatus(UINT8 tid);

	/////////////////////////////////////////////////////////////////////////////////
	// IO 功能
	// Swrite没有tid，防止客户当流数据包使用，发送不能支持重入，需要加锁
	std::mutex                  mtxNread;
	std::mutex                  mtxNwrite;
	std::mutex                  mtxSwrite;

	/////////////////////////////////////////////////////////////////////////////////
	// 消息
	// 64个信箱，响应包无法区分是
	std::mutex                  mtxMsg[64][4];  // 消息支持4个信箱 4个信件
	std::atomic<bool>           msgtag[256];       // 每个消息包的响应标识{letter(2b), mbox(2b), msgseg(4b)}
	SRIO_RX_PKT                 msgresp[256];

	CircularBuffer<SRIO_DB_INFO> DB;

public:
	void   SetHostId(UINT16 id) { hostID = id; };
	UINT16 GetHostId() { return hostID; };

	//////////////////////////////////////////////////////////////////////////////
	// 门铃
	INT32 DoorbellSend(UINT16 dstid, UINT16 info, UINT32 usWait);

	//////////////////////////////////////////////////////////////////////////////
	// Nwrite NRead Swrite Nwrite_R
	INT32 Nread(UINT16 dstid, UINT64 destAddr, PVOID buf, UINT32 size, UINT32 usWait = 3000000);
	INT32 Nwrite(UINT16 dstid, UINT64 destAddr, PVOID buf, UINT32 size, UINT32 usWait = 3000000);
	INT32 Swrite(UINT16 dstid, UINT64 destAddr, PVOID buf, UINT32 size, UINT32 usWait = 3000000);

	//////////////////////////////////////////////////////////////////////////////
	// Message
	INT32 Message(UINT16 dstid, UINT16 mailbox, UINT16 letter, PVOID buf, UINT32 size, UINT32 usWait = 3000000);

	/*
	   消息最大支持拆分为16个数据包；
	   除了最后一包长度可变，其余包要求长度相同；
	   单包只支持8、16、32、64、128、256几种长度；
	   MsgSizeParser 函数输入一个大小，判断长度是否能满足消息长度要求。
	*/
	bool MsgSizeParser(UINT32 size, UINT32 &count, UINT32 &sszie, UINT32 &lsize);
	//////////////////////////////////////////////////////////////////////////////
	// Datastream
	INT32 Datastream(UINT16	destID, UINT16 streamID, PVOID pBuffer, UINT16 size, UINT16 ctrl);


	//////////////////////////////////////////////////////////////////////////////
	// Maintain

};

HOST::HOST()
{
	this->hostID = 0;
	this->srcTid = 0;
	for (size_t i = 0; i < 256; i++) {
		this->tidUse[i] = false;
		this->tidSts[i] = false;
		memset(&this->respPkt[i], 0, sizeof(SRIO_RX_PKT));
	}
}

HOST::~HOST()
{
}

#endif