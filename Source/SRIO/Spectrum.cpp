#include "SRIO.h"
#include "../MicroDelay/MicroTimer.h"

INT32 SRIO::SpectReadBlock(PSRIO_SPECT_PKT pPktBuf, PUINT32 pPktNum)
{
	if ((pPktBuf == NULL)) {
		(*pPktNum) = 0;
		return  SRIO_ERR_PARAM;
	}
	SRIO_RX_PKT rpkt;
	UINT32		spect_pkt_len = 0;
	size_t		total_needread = 0;
	size_t		rcnt = 0;
	size_t hd_len = this->passthrough ? RX_COM_Len_Passthrough : RX_COM_Len;
	for (UINT32 i = 0; i < (*pPktNum); i++)
	{
		// 从缓冲器中预读取包头信息
		if (spect.Read((PUINT8)&rpkt, hd_len)<hd_len)
		{
			//数据不足，等待
			spect.WaitUntil(2);
			continue;
		}
		//验证SOF
		if (rpkt.SOF_mesg != 0xaaaa5555)
		{
			UINT8 dummy;
			spect.ReadAndPop(&dummy, 1);//不是有效数，丢弃
			continue;
		}
		total_needread = rpkt.data_len + hd_len;
		if (spect.GetUsedSize() < total_needread)
		{
			//数据不完整，等待
			spect.WaitUntil(2);
			continue;
		}
		if (this->spect.ReadAndPop((PUINT8)&rpkt, total_needread)) {

			pPktBuf[i].seqNum  = spectCnt++;
			pPktBuf[i].len = rpkt.data_len;

			pPktBuf[i].timetag.hour = rpkt.time.hour;
			pPktBuf[i].timetag.min = rpkt.time.min;
			pPktBuf[i].timetag.sec = rpkt.time.sec;
			pPktBuf[i].timetag.ms = rpkt.time.ms;
			pPktBuf[i].timetag.us = rpkt.time.us;
			pPktBuf[i].timetag.ns = rpkt.time.cnt;
			//printf("total_needread=0x%x\n", pPktBuf[i].len);
			memcpy(&pPktBuf[i].frame, &rpkt.hd, rpkt.data_len+8);//多一个头

		}
		else {
			(*pPktNum) = i;
			return SRIO_API_SUCCESS;
		}
	}
	return SRIO_API_SUCCESS;
}

void SRIO::SpectStart(UINT32 type)
{

	UINT32 val = this->ReadChannelReg(SPEC_MON_PKT_ENABLE);
	val = BIT_SET(val, 0);
	this->WriteChannelReg(SPEC_MON_PKT_ENABLE, val);
	if (!this->spectflag) {
		this->spectCnt = 0;
		this->spect.Reset();
		this->spectflag = true;
	}
}

void SRIO::SpectStop()
{
	UINT32 val = this->ReadChannelReg(SPEC_MON_PKT_ENABLE);
	val = BIT_CLR(val, 0);
	this->WriteChannelReg(SPEC_MON_PKT_ENABLE, val);

	this->spectflag = false;
	this->spect.Reset();
	this->spectCnt = 0;
}


INT32 SRIO::SpectModeSet(UINT32 mode)
{
	UINT32 val = this->ReadChannelReg(SPEC_MON_PKT_ENABLE);

	switch (mode)
	{
		case (SPECT_MODE_NORMAL):
			val = BIT_CLR(val, 1U); // 关闭过滤
			val = BIT_CLR(val, 3U); // 关闭触发
			break;
		case (SPECT_MODE_FILTER):
			val = BIT_SET(val, 1U); // 打开过滤
			val = BIT_CLR(val, 3U); // 关闭触发
			break;
		case (SPECT_MODE_TRIG_S):
			val = BIT_CLR(val, 1U); // 关闭过滤
			val = BIT_SET(val, 3U); // 打开触发
			val = BIT_SET(val, 4U); // 单次触发
			val = BIT_SET(val, 5U); // 单次触发启动
			break;
		case (SPECT_MODE_TRIG_C):
			val = BIT_CLR(val, 1U); // 关闭过滤
			val = BIT_SET(val, 3U); // 打开触发
			val = BIT_CLR(val, 4U); // 连续触发
			break;
		default:
			return SRIO_ERR_PARAM;
	}
	
	this->WriteChannelReg(SPEC_MON_PKT_ENABLE, val);
	return SRIO_API_SUCCESS;
}

INT32 SRIO::SpectFilterLogic(bool noteq)
{
	UINT32 val =  this->ReadChannelReg(SPEC_MON_PKT_ENABLE);

	if(noteq)
		val = BIT_SET(val, 2U);
	else
		val = BIT_CLR(val, 2U);

	this->WriteChannelReg(SPEC_MON_PKT_ENABLE, val);
	return SRIO_API_SUCCESS;
}

INT32 SRIO::SpectTrigDeep(UINT32 deep)
{
	this->WriteChannelReg(SPEC_MON_TRIG_DEEP, deep);
	return SRIO_API_SUCCESS;
}

INT32 SRIO::SpectFilterConditionSet(UINT32 idx, SRIO_SPECT_CONDITION cond)
{
	if(idx >= 4)
		return SRIO_ERR_PARAM;

	((PUINT32)cond.mask)[0] = wTarget::ByteSwap32(((PUINT32)cond.mask)[0]);
	((PUINT32)cond.mask)[1] = wTarget::ByteSwap32(((PUINT32)cond.mask)[1]);
	((PUINT32)cond.mask)[2] = wTarget::ByteSwap32(((PUINT32)cond.mask)[2]);
	((PUINT32)cond.mask)[3] = wTarget::ByteSwap32(((PUINT32)cond.mask)[3]);
	((PUINT32)cond.mask)[4] = wTarget::ByteSwap32(((PUINT32)cond.mask)[4]);
	((PUINT32)cond.value)[0] = wTarget::ByteSwap32(((PUINT32)cond.value)[0]);
	((PUINT32)cond.value)[1] = wTarget::ByteSwap32(((PUINT32)cond.value)[1]);
	((PUINT32)cond.value)[2] = wTarget::ByteSwap32(((PUINT32)cond.value)[2]);
	((PUINT32)cond.value)[3] = wTarget::ByteSwap32(((PUINT32)cond.value)[3]);
	((PUINT32)cond.value)[4] = wTarget::ByteSwap32(((PUINT32)cond.value)[4]);

	for (UINT32 iter = 0; iter < 5; iter++) {
		this->WriteChannelReg(SPECT_FILTER_COND_MASK(idx, iter), ((PUINT32)cond.mask)[iter]);
		this->WriteChannelReg(SPECT_FILTER_COND_VALUE(idx, iter), ((PUINT32)cond.value)[iter]);
	}

	UINT32 val = this->ReadChannelReg(SPEC_MON_PKT_ENABLE);
	val = BIT_SET(val, 6U+idx);
	this->WriteChannelReg(SPEC_MON_PKT_ENABLE, val);

	return SRIO_API_SUCCESS;
}
INT32 SRIO::SpectFilterConditionClear(UINT32 idx)
{
	if (idx >= 4)
		return SRIO_ERR_PARAM;

	for (UINT32 iter = 0; iter < 5; iter++) {
		this->WriteChannelReg(SPECT_FILTER_COND_MASK(idx, iter), 0);
		this->WriteChannelReg(SPECT_FILTER_COND_VALUE(idx, iter), 0);
	}

	UINT32 val = this->ReadChannelReg(SPEC_MON_PKT_ENABLE);
	val = BIT_CLR(val, 6U + idx);
	this->WriteChannelReg(SPEC_MON_PKT_ENABLE, val);

	return SRIO_API_SUCCESS;
}

INT32 SRIO::SpectTrigConditionSet(UINT32 idx, SRIO_SPECT_CONDITION cond)
{
	if (idx >= 4)
		return SRIO_ERR_PARAM;

	((PUINT32)cond.mask)[0] = wTarget::ByteSwap32(((PUINT32)cond.mask)[0]);
	((PUINT32)cond.mask)[1] = wTarget::ByteSwap32(((PUINT32)cond.mask)[1]);
	((PUINT32)cond.mask)[2] = wTarget::ByteSwap32(((PUINT32)cond.mask)[2]);
	((PUINT32)cond.mask)[3] = wTarget::ByteSwap32(((PUINT32)cond.mask)[3]);
	((PUINT32)cond.mask)[4] = wTarget::ByteSwap32(((PUINT32)cond.mask)[4]);
	((PUINT32)cond.value)[0] = wTarget::ByteSwap32(((PUINT32)cond.value)[0]);
	((PUINT32)cond.value)[1] = wTarget::ByteSwap32(((PUINT32)cond.value)[1]);
	((PUINT32)cond.value)[2] = wTarget::ByteSwap32(((PUINT32)cond.value)[2]);
	((PUINT32)cond.value)[3] = wTarget::ByteSwap32(((PUINT32)cond.value)[3]);
	((PUINT32)cond.value)[4] = wTarget::ByteSwap32(((PUINT32)cond.value)[4]);

	for (UINT32 iter = 0; iter < 5; iter++) {
		this->WriteChannelReg(SPECT_TRIG_COND_MASK(idx, iter), ((PUINT32)cond.mask)[iter]);
		this->WriteChannelReg(SPECT_TRIG_COND_VALUE(idx, iter), ((PUINT32)cond.value)[iter]);
	}

	UINT32 val = this->ReadChannelReg(SPEC_MON_PKT_ENABLE);
	val = BIT_SET(val, 10U + idx);
	this->WriteChannelReg(SPEC_MON_PKT_ENABLE, val);

	return SRIO_API_SUCCESS;
}

INT32 SRIO::SpectTrigConditionClear(UINT32 idx)
{
	if (idx >= 4)
		return SRIO_ERR_PARAM;

	for (UINT32 iter = 0; iter < 5; iter++) {
		this->WriteChannelReg(SPECT_TRIG_COND_MASK(idx, iter), 0);
		this->WriteChannelReg(SPECT_TRIG_COND_VALUE(idx, iter), 0);
	}

	UINT32 val = this->ReadChannelReg(SPEC_MON_PKT_ENABLE);
	val = BIT_CLR(val, 10U + idx);
	this->WriteChannelReg(SPEC_MON_PKT_ENABLE, val);

	return SRIO_API_SUCCESS;
}


INT32  SRIO::SpectGetStat(UINT32 id, PSRIO_STATS pStat)
{
	if (!pStat)
		return SRIO_ERR_PARAM;

	if (id > 0xFFFF)
		memcpy(pStat, &this->spectRecvStat, sizeof(SRIO_STATS));
	else
		memcpy(pStat, &this->spectPortStat[id], sizeof(SRIO_STATS));

	return SRIO_API_SUCCESS;
}