#include "SRIO.h"
#include "../MicroDelay/MicroTimer.h"

INT32 SRIO::MonStart(UINT32 direction)
{
	UINT32 value = 0;

	
	
	if (direction == Transmit)
	{
		this->monTXDirection = true;
		value = this->ReadChannelReg(MON_ENABLE);
		value = BIT_SET(value, 0);
		this->WriteChannelReg(MON_ENABLE, value);//监控使能
		this->mont.Reset();
		this->seqnumTX = 0;
	}
	else if (direction == Receive)
	{
		this->monRXDirection = true;
		value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
		value = BIT_SET(value, 0);
		this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);//监控使能
		this->monr.Reset();
		this->seqnumRX = 0;
	}
	if ((monType == MON_MODE_TRIG_S) ||
		(monType == MON_MODE_TRIG_C)
		) {
		this->monTrigStatus = MON_TRIG_WAIT;
	}
	else {
		this->monTrigStatus = MON_TRIG_STOP;
	}

	this->monflag = true;


	return SRIO_API_SUCCESS;
}

void SRIO::MonStop(UINT32 direction)
{
	UINT32 value;
	if (direction == Transmit)
	{
		value = this->ReadChannelReg(MON_ENABLE);
		value = BIT_CLR(value, 0);
		this->WriteChannelReg(MON_ENABLE, 0);// 监控禁用
		this->mont.Reset();
		this->seqnumTX = 0;
	}
	else if (direction == Receive)
	{
		value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
		value = BIT_CLR(value, 0);
		this->WriteChannelReg(MON_ENABLE + MON_OFFSET, 0);//监控禁用
		this->monr.Reset();
		this->seqnumRX = 0;
	}
	this->monflag = false;

}

INT32  SRIO::GetRecvStat(UINT32 id, PSRIO_STATS pStat)
{
	if ((pStat == NULL)) {
		return  SRIO_ERR_PARAM;
	}

	if(id>0xFFFF)
		memcpy(pStat, &this->traceRecvStat, sizeof(SRIO_STATS));
	else
		memcpy(pStat, &this->tracePortRecvStat[id], sizeof(SRIO_STATS));
	return SRIO_API_SUCCESS;
}

INT32  SRIO::GetSendStat(UINT32 id, PSRIO_STATS pStat)
{
	if ((pStat == NULL)) {
		return  SRIO_ERR_PARAM;
	}

	if (id > 0xFFFF)
		memcpy(pStat, &this->traceSendStat, sizeof(SRIO_STATS));
	else
		memcpy(pStat, &this->tracePortSendStat[id], sizeof(SRIO_STATS));
	return SRIO_API_SUCCESS;
}

void SRIO::MonConditionClear(UINT32 idx, UINT32 direction)
{ 
	this->monCondEn[idx] = false; 
	UINT32 value;
	if (direction == Transmit)
	{
		value = this->ReadChannelReg(MON_ENABLE);
	}
	else if (direction == Receive)
	{
		value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
	}
	switch (idx)
	{
	case 1:
		if (direction == Transmit)
		{
			value = BIT_CLR(value, 6);
		}
		else if (direction == Receive)
		{
			value = BIT_CLR(value, 6);
		}
		break;
	case 2:
		if (direction == Transmit)
		{
			value = BIT_CLR(value, 7);
		}
		else if (direction == Receive)
		{
			value = BIT_CLR(value, 7);
		}
		break;
	case 3:
		if (direction == Transmit)
		{
			value = BIT_CLR(value, 8);
		}
		else if (direction == Receive)
		{
			value = BIT_CLR(value, 8);
		}
		break;
	case 4:
		if (direction == Transmit)
		{
			value = BIT_CLR(value, 9);
		}
		else if (direction == Receive)
		{
			value = BIT_CLR(value, 9);
		}
		break;
	}
	if (direction == Transmit)
	{
		this->WriteChannelReg(MON_ENABLE, value);
	}
	else if (direction == Receive)
	{
		this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
	}
}

void SRIO::MonConditionSet(UINT32 idx, SRIO_MON_CONDITION &cond, UINT32 direction,UINT32 type)
{ 
	//monCond[idx] = cond; 
	//monCond[idx].destIdValue &= monCond[idx].destIdMask;
	//monCond[idx].srcIdValue &= monCond[idx].srcIdMask;
	//monCond[idx].headerValue.value.QuadPart &= monCond[idx].headerMask.value.QuadPart;
	UINT32 value = 0;
	this->monCondEn[idx] = true; 
	switch (idx)
	{
	case 1:
		if (direction == Transmit)
		{
			if (type == filter)
			{
				this->WriteChannelReg(FILTER_ID_VALUE0, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(FILTER_ID_MASK0, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(FILTER_HEADER_DW1_VALUE0, cond.headerValue.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_VALUE0, cond.headerValue.value.LowPart);
				this->WriteChannelReg(FILTER_HEADER_DW1_MASK0, cond.headerMask.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_MASK0, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE);
				value = BIT_SET(value, 6);//ID 有效
				value = BIT_SET(value, 7);//header 有效
				value = BIT_SET(value, 1);//过滤开关
				this->WriteChannelReg(MON_ENABLE, value);
			}
			else if (type == trigger)
			{
				this->WriteChannelReg(TRIG_ID_VALUE0, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(TRIG_ID_MASK0, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(TRIG_HEADER_DW1_VALUE0, cond.headerValue.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_VALUE0, cond.headerValue.value.LowPart);
				this->WriteChannelReg(TRIG_HEADER_DW1_MASK0, cond.headerMask.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_MASK0, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE);
				value = BIT_SET(value, 14);//ID 有效
				value = BIT_SET(value, 15);//header 有效
				value = BIT_SET(value, 3);//触发开关
				this->WriteChannelReg(MON_ENABLE, value);
			}
		}
		else if (direction == Receive)
		{
			if (type == filter)
			{
				this->WriteChannelReg(FILTER_ID_VALUE0 + MON_OFFSET, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(FILTER_ID_MASK0 + MON_OFFSET, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(FILTER_HEADER_DW1_VALUE0 + MON_OFFSET, cond.headerValue.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_VALUE0 + MON_OFFSET, cond.headerValue.value.LowPart);
				this->WriteChannelReg(FILTER_HEADER_DW1_MASK0 + MON_OFFSET, cond.headerMask.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_MASK0 + MON_OFFSET, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
				value = BIT_SET(value, 6);//ID 有效
				value = BIT_SET(value, 7);//header 有效
				value = BIT_SET(value, 1);//过滤开关
				this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
			}
			else if (type == trigger)
			{
				this->WriteChannelReg(TRIG_ID_VALUE0 + MON_OFFSET, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(TRIG_ID_MASK0 + MON_OFFSET, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(TRIG_HEADER_DW1_VALUE0 + MON_OFFSET, cond.headerValue.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_VALUE0 + MON_OFFSET, cond.headerValue.value.LowPart);
				this->WriteChannelReg(TRIG_HEADER_DW1_MASK0 + MON_OFFSET, cond.headerMask.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_MASK0 + MON_OFFSET, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
				value = BIT_SET(value, 14);//ID 有效
				value = BIT_SET(value, 15);//header 有效
				value = BIT_SET(value, 3);//触发开关
				this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
			}
		}
		break;
	case 2:
		if (direction == Transmit)
		{
			if (type == filter)
			{
				this->WriteChannelReg(FILTER_ID_VALUE1, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(FILTER_ID_MASK1, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(FILTER_HEADER_DW1_VALUE1, cond.headerValue.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_VALUE1, cond.headerValue.value.LowPart);
				this->WriteChannelReg(FILTER_HEADER_DW1_MASK1, cond.headerMask.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_MASK1, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE);
				value = BIT_SET(value, 8);//ID 有效
				value = BIT_SET(value, 9);//header 有效
				value = BIT_SET(value, 1);//过滤开关
				this->WriteChannelReg(MON_ENABLE, value);
			}
			else if (type == trigger)
			{
				this->WriteChannelReg(TRIG_ID_VALUE1, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(TRIG_ID_MASK1, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(TRIG_HEADER_DW1_VALUE1, cond.headerValue.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_VALUE1, cond.headerValue.value.LowPart);
				this->WriteChannelReg(TRIG_HEADER_DW1_MASK1, cond.headerMask.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_MASK1, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE);
				value = BIT_SET(value, 16);//ID 有效
				value = BIT_SET(value, 17);//header 有效
				value = BIT_SET(value, 3);//触发开关
				this->WriteChannelReg(MON_ENABLE, value);
			}
		}
		else if (direction == Receive)
		{
			if (type == filter)
			{
				this->WriteChannelReg(FILTER_ID_VALUE1 + MON_OFFSET, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(FILTER_ID_MASK1 + MON_OFFSET, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(FILTER_HEADER_DW1_VALUE1 + MON_OFFSET, cond.headerValue.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_VALUE1 + MON_OFFSET, cond.headerValue.value.LowPart);
				this->WriteChannelReg(FILTER_HEADER_DW1_MASK1 + MON_OFFSET, cond.headerMask.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_MASK1 + MON_OFFSET, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
				value = BIT_SET(value, 8);//ID 有效
				value = BIT_SET(value, 9);//header 有效
				value = BIT_SET(value, 1);//过滤开关
				this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
			}
			else if (type == trigger)
			{
				this->WriteChannelReg(TRIG_ID_VALUE1 + MON_OFFSET, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(TRIG_ID_MASK1 + MON_OFFSET, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(TRIG_HEADER_DW1_VALUE1 + MON_OFFSET, cond.headerValue.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_VALUE1 + MON_OFFSET, cond.headerValue.value.LowPart);
				this->WriteChannelReg(TRIG_HEADER_DW1_MASK1 + MON_OFFSET, cond.headerMask.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_MASK1 + MON_OFFSET, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
				value = BIT_SET(value, 16);//ID 有效
				value = BIT_SET(value, 17);//header 有效
				value = BIT_SET(value, 3);//触发开关
				this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
			}
		}
		break;
	case 3:
		if (direction == Transmit)
		{
			if (type == filter)
			{
				this->WriteChannelReg(FILTER_ID_VALUE2, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(FILTER_ID_MASK2, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(FILTER_HEADER_DW1_VALUE2, cond.headerValue.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_VALUE2, cond.headerValue.value.LowPart);
				this->WriteChannelReg(FILTER_HEADER_DW1_MASK2, cond.headerMask.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_MASK2, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE);
				value = BIT_SET(value, 10);//ID 有效
				value = BIT_SET(value, 11);//header 有效
				value = BIT_SET(value, 1);//过滤开关
				this->WriteChannelReg(MON_ENABLE, value);
			}
			else if (type == trigger)
			{
				this->WriteChannelReg(TRIG_ID_VALUE2, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(TRIG_ID_MASK2, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(TRIG_HEADER_DW1_VALUE2, cond.headerValue.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_VALUE2, cond.headerValue.value.LowPart);
				this->WriteChannelReg(TRIG_HEADER_DW1_MASK2, cond.headerMask.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_MASK2, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE);
				value = BIT_SET(value, 18);//ID 有效
				value = BIT_SET(value, 19);//header 有效
				value = BIT_SET(value, 3);//触发开关
				this->WriteChannelReg(MON_ENABLE, value);
			}
		}
		else if (direction == Receive)
		{
			if (type == filter)
			{
				this->WriteChannelReg(FILTER_ID_VALUE2 + MON_OFFSET, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(FILTER_ID_MASK2 + MON_OFFSET, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(FILTER_HEADER_DW1_VALUE2 + MON_OFFSET, cond.headerValue.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_VALUE2 + MON_OFFSET, cond.headerValue.value.LowPart);
				this->WriteChannelReg(FILTER_HEADER_DW1_MASK2 + MON_OFFSET, cond.headerMask.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_MASK2 + MON_OFFSET, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
				value = BIT_SET(value, 10);//ID 有效
				value = BIT_SET(value, 11);//header 有效
				value = BIT_SET(value, 1);//过滤开关
				this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
			}
			else if (type == trigger)
			{
				this->WriteChannelReg(TRIG_ID_VALUE2 + MON_OFFSET, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(TRIG_ID_MASK2 + MON_OFFSET, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(TRIG_HEADER_DW1_VALUE2 + MON_OFFSET, cond.headerValue.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_VALUE2 + MON_OFFSET, cond.headerValue.value.LowPart);
				this->WriteChannelReg(TRIG_HEADER_DW1_MASK2 + MON_OFFSET, cond.headerMask.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_MASK2 + MON_OFFSET, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
				value = BIT_SET(value, 18);//ID 有效
				value = BIT_SET(value, 19);//header 有效
				value = BIT_SET(value, 3);//触发开关
				this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
			}
		}
		break;
	case 4:
		if (direction == Transmit)
		{
			if (type == filter)
			{
				this->WriteChannelReg(FILTER_ID_VALUE3, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(FILTER_ID_MASK3, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(FILTER_HEADER_DW1_VALUE3, cond.headerValue.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_VALUE3, cond.headerValue.value.LowPart);
				this->WriteChannelReg(FILTER_HEADER_DW1_MASK3, cond.headerMask.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_MASK3, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE);
				value = BIT_SET(value, 12);//ID 有效
				value = BIT_SET(value, 13);//header 有效
				value = BIT_SET(value, 1);//过滤开关
				this->WriteChannelReg(MON_ENABLE, value);
			}
			else if (type == trigger)
			{
				this->WriteChannelReg(TRIG_ID_VALUE3, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(TRIG_ID_MASK3, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(TRIG_HEADER_DW1_VALUE3, cond.headerValue.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_VALUE3, cond.headerValue.value.LowPart);
				this->WriteChannelReg(TRIG_HEADER_DW1_MASK3, cond.headerMask.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_MASK3, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE);
				value = BIT_SET(value, 20);//ID 有效
				value = BIT_SET(value, 21);//header 有效
				value = BIT_SET(value, 3);//触发开关
				this->WriteChannelReg(MON_ENABLE, value);
			}
		}
		else if (direction == Receive)
		{
			if (type == filter)
			{
				this->WriteChannelReg(FILTER_ID_VALUE3 + MON_OFFSET, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(FILTER_ID_MASK3 + MON_OFFSET, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(FILTER_HEADER_DW1_VALUE3 + MON_OFFSET, cond.headerValue.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_VALUE3 + MON_OFFSET, cond.headerValue.value.LowPart);
				this->WriteChannelReg(FILTER_HEADER_DW1_MASK3 + MON_OFFSET, cond.headerMask.value.HighPart);
				this->WriteChannelReg(FILTER_HEADER_DW2_MASK3 + MON_OFFSET, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
				value = BIT_SET(value, 12);//ID 有效
				value = BIT_SET(value, 13);//header 有效
				value = BIT_SET(value, 1);//过滤开关
				this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
			}
			else if (type == trigger)
			{
				this->WriteChannelReg(TRIG_ID_VALUE3 + MON_OFFSET, (cond.srcIdValue << 16 | cond.destIdValue));
				this->WriteChannelReg(TRIG_ID_MASK3 + MON_OFFSET, (cond.srcIdMask << 16 | cond.destIdMask));
				this->WriteChannelReg(TRIG_HEADER_DW1_VALUE3 + MON_OFFSET, cond.headerValue.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_VALUE3 + MON_OFFSET, cond.headerValue.value.LowPart);
				this->WriteChannelReg(TRIG_HEADER_DW1_MASK3 + MON_OFFSET, cond.headerMask.value.HighPart);
				this->WriteChannelReg(TRIG_HEADER_DW2_MASK3 + MON_OFFSET, cond.headerMask.value.LowPart);
				value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
				value = BIT_SET(value, 20);//ID 有效
				value = BIT_SET(value, 21);//header 有效
				value = BIT_SET(value, 3);//触发开关
				this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
			}
		}
		break;
	}

};

bool SRIO::MonConditionCheck(PSRIO_RX_PKT pkt)
{
	bool rval =
		(this->monCondEn[0] &&
		((this->monCond[0].destIdValue) == (this->monCond[0].destIdMask&pkt->dstId)) &&
			((this->monCond[0].srcIdValue) == (this->monCond[0].srcIdMask&pkt->srcId)) &&
			((this->monCond[0].headerValue.value.QuadPart) == (this->monCond[0].headerMask.value.QuadPart&pkt->hd.value.QuadPart))
			)
		||
		(this->monCondEn[1] &&
		((this->monCond[1].destIdValue) == (this->monCond[1].destIdMask&pkt->dstId)) &&
			((this->monCond[1].srcIdValue) == (this->monCond[1].srcIdMask&pkt->srcId)) &&
			((this->monCond[1].headerValue.value.QuadPart) == (this->monCond[1].headerMask.value.QuadPart&pkt->hd.value.QuadPart))
			)
		||
		(this->monCondEn[2] &&
		((this->monCond[2].destIdValue) == (this->monCond[2].destIdMask&pkt->dstId)) &&
			((this->monCond[2].srcIdValue) == (this->monCond[2].srcIdMask&pkt->srcId)) &&
			((this->monCond[2].headerValue.value.QuadPart) == (this->monCond[2].headerMask.value.QuadPart&pkt->hd.value.QuadPart))
			)
		||
		(this->monCondEn[3] &&
		((this->monCond[3].destIdValue) == (this->monCond[3].destIdMask&pkt->dstId)) &&
			((this->monCond[3].srcIdValue) == (this->monCond[3].srcIdMask&pkt->srcId)) &&
			((this->monCond[3].headerValue.value.QuadPart) == (this->monCond[3].headerMask.value.QuadPart&pkt->hd.value.QuadPart))
			);

	return this->monLogicNot ? (!rval) : rval;
}

INT32 SRIO::MonSetTrig(UINT32 deep, UINT32  offset,UINT32 direction)
{	
	if (deep > SRIO_MON_RING_SIZE)
		return SRIO_ERR_PARAM;
	if (monTrigOffset >= monTrigDeep)
		return SRIO_ERR_PARAM;

	monTrigDeep = deep;
	monTrigOffset = offset;
	if(direction == Transmit)
		this->WriteChannelReg(MON_TRIG_DEEP, deep);
	else if(direction == Receive)
		this->WriteChannelReg(MON_TRIG_DEEP + MON_OFFSET, deep);
	return SRIO_API_SUCCESS;
}

void SRIO::MonConditionLogic(bool eq, UINT32 direction)
{ 
	UINT32 value = 0;
	monLogicNot = (!eq); 

	if (direction == Transmit)
	{
		value = this->ReadChannelReg(MON_ENABLE);
		if (eq)
			value = BIT_SET(value, 2);
		else
			value = BIT_CLR(value, 2);
		this->WriteChannelReg(MON_ENABLE, value);
	}
	else if (direction == Receive)
	{
		value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
		if (eq)
			value = BIT_SET(value, 2);
		else
			value = BIT_CLR(value, 2);
		this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
	}

}

void SRIO::MonitorThread(void)
{
	SRIO_IO_INFO info;
	SRIO_RX_PKT rpkt;
	SRIO_MON_PKT pPktBuf;
	UINT32       len;
	UINT32		pkt_cnt = 0;
	UINT16		srcId = 0;
	UINT16		dstId = 0;
	UINT32		mont_pkt_cnt = 0;
	UINT32		monr_pkt_cnt = 0;
	while (true)
	{
		while (this->monflag)
		{
			// 从缓冲器中读取1包
			if (this->monTXDirection)
			{
				// 从缓冲器中预读取长度信息
				if (!mont.ReadAndPop((PUINT8)&mont_pkt_cnt, 4))
				{
					MicroTimer::MicroDelay(1000);
					continue;
				}
				if (this->mont.ReadAndPop((PUINT8)&rpkt, mont_pkt_cnt)) {

					pPktBuf.dstid = rpkt.dstId;
					pPktBuf.srcid = rpkt.srcId;
					pPktBuf.seqnum = ++this->seqnumTX;
					pPktBuf.hd.value.QuadPart = rpkt.hd.value.QuadPart;
					pPktBuf.len = rpkt.data_len;

					pPktBuf.timetag.hour = rpkt.time.hour;
					pPktBuf.timetag.min = rpkt.time.min;
					pPktBuf.timetag.sec = rpkt.time.sec;
					pPktBuf.timetag.ms = rpkt.time.ms;
					pPktBuf.timetag.us = rpkt.time.us;
					pPktBuf.timetag.ns = rpkt.time.cnt;
					memcpy(pPktBuf.data, rpkt.data, (rpkt.data_len - 8));//数据长度-包头
					SRIO_MonCALLBACK tempcall = monCall;
					if (tempcall) {
						tempcall(this, pPktBuf.len, &pPktBuf);
					}
					mont_pkt_cnt++;
					if (mont_pkt_cnt > 1000)
						mont_pkt_cnt = 0;
				}
			}
			if (this->monRXDirection)
			{
				// 从缓冲器中预读取长度信息
				if (!monr.ReadAndPop((PUINT8)&monr_pkt_cnt, 4))
				{
					MicroTimer::MicroDelay(1000);
					continue;
				}
				if (this->monr.ReadAndPop((PUINT8)&rpkt, monr_pkt_cnt))
				{

					pPktBuf.dstid = rpkt.dstId;
					pPktBuf.srcid = rpkt.srcId;
					pPktBuf.seqnum = ++this->seqnumRX;
					pPktBuf.hd.value.QuadPart = rpkt.hd.value.QuadPart;
					//pPktBuf[i].dir = rpkt.dir ? 3 : 2;
					pPktBuf.len = rpkt.data_len;

					pPktBuf.timetag.hour = rpkt.time.hour;
					pPktBuf.timetag.min = rpkt.time.min;
					pPktBuf.timetag.sec = rpkt.time.sec;
					pPktBuf.timetag.ms = rpkt.time.ms;
					pPktBuf.timetag.us = rpkt.time.us;
					pPktBuf.timetag.ns = rpkt.time.cnt;

					memcpy(pPktBuf.data, rpkt.data, (rpkt.data_len - 8));//数据长度-包头
					SRIO_MonCALLBACK tempcall = monCall;
					if (tempcall) {
						tempcall(this, pPktBuf.len, &pPktBuf);
					}
					monr_pkt_cnt++;
					if (monr_pkt_cnt > 1000)
						monr_pkt_cnt = 0;
				}
			}
		}
		MicroTimer::MicroDelay(10000);
		if (this->threadFlag == false)
			break;
	}
}

void SRIO::MonSetMode(UINT32 mode,UINT32 direction)
{
	UINT32 value = 0;
	if (direction == Transmit)
	{
		value = this->ReadChannelReg(MON_ENABLE);
	}
	else if (direction == Receive)
	{
		value = this->ReadChannelReg(MON_ENABLE + MON_OFFSET);
	}
	switch (mode)
	{
	case (MON_MODE_NORMAL) :
		value = BIT_CLR(value, 1); // 关闭过滤
		value = BIT_CLR(value, 3); // 关闭触发
		break;
	case (MON_MODE_FILTER) :
		value = BIT_SET(value, 1); // 打开过滤
		value = BIT_CLR(value, 3); // 关闭触发
		break;
	case (MON_MODE_TRIG_S) :
		value = BIT_CLR(value, 1); // 关闭过滤
		value = BIT_SET(value, 3); // 打开触发
		value = BIT_SET(value, 4); // 单次触发
		value = BIT_SET(value, 5); // 单次触发启动
		break;
	case (MON_MODE_TRIG_C) :
		value = BIT_CLR(value, 1); // 关闭过滤
		value = BIT_SET(value, 3); // 打开触发
		value = BIT_CLR(value, 4); // 连续触发
		break;
	}
	if (direction == Transmit)
	{
		this->WriteChannelReg(MON_ENABLE, value);
	}
	else if (direction == Receive)
	{
		this->WriteChannelReg(MON_ENABLE + MON_OFFSET, value);
	}
	monType = mode; 
}