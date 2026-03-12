#include "SRIO.h"
#include "../MicroDelay/MicroTimer.h"

#define     XSRIO_IMP_MRIR_OFFSET 		((UINT32)(0x00010100))  /**< Maintenance Request*/

INT32 SRIO::LocalRead(UINT32 offset, PUINT32 pData)
{
	UINT64 waitTimer = MicroTimer::TimerSet(100000);
	this->WriteChannelReg(MAINT_RADDR, offset);
	*pData = this->ReadChannelReg(MAINT_RDATA);
	MicroTimer::MicroDelay(100000);
	(*pData) = this->ReadChannelReg(MAINT_RDATA);
	return SRIO_API_SUCCESS;
}

INT32 SRIO::LocalWrite(UINT32 offset, UINT32 data)
{
	UINT64 waitTimer = MicroTimer::TimerSet(100000);
	this->WriteChannelReg(MAINT_WADDR, offset);
	this->WriteChannelReg(MAINT_WDATA, data);
	return SRIO_API_SUCCESS;
}


INT32 SRIO::MaintRead(UINT16 destID, UINT8 hopCnt, UINT32 offset, PUINT32 pData)
{
#if 0	
	UINT32 addr = (offset | (((UINT32)hopCnt + 1) << 24));

	LocalWrite(XSRIO_IMP_MRIR_OFFSET, destID);

	UINT64 waitTimer = MicroTimer::TimerSet(100000);
	this->WriteChannelReg(MAINT_RADDR, addr);
	(*pData) = this->ReadChannelReg(MAINT_RDATA);

	MicroTimer::MicroDelay(100000);

	(*pData) = this->ReadChannelReg(MAINT_RDATA);

	return SRIO_API_SUCCESS;
#else 
	int done = 0;
	this->WriteChannelReg(MAINT_RADDR, offset);
	while (1)
	{
		done = this->ReadChannelReg(MAINT_WR_RD_DONE);
		if (done == 0)
		{
			MicroTimer::MicroDelay(10000);
			continue;
		}
		else
			break;
	}
	(*pData) = this->ReadChannelReg(MAINT_RDATA);
	return SRIO_API_SUCCESS;
#endif
}

INT32 SRIO::MaintWrite(UINT16 destID, UINT8 hopCnt, UINT32 offset, UINT32 data)
{
#if 0
	UINT32 addr = (offset | (((UINT32)hopCnt + 1) << 24));

	LocalWrite(XSRIO_IMP_MRIR_OFFSET, destID);

	UINT64 waitTimer = MicroTimer::TimerSet(100000);
	this->WriteChannelReg(MAINT_WADDR, addr);
	this->WriteChannelReg(MAINT_WDATA, data);

	return SRIO_API_SUCCESS;
#else
	int done = 0;
	this->WriteChannelReg(MAINT_WADDR, offset);
	while (1)
	{
		done = this->ReadChannelReg(MAINT_WR_RD_DONE);
		if (done == 0)
		{
			MicroTimer::MicroDelay(10000);
			continue;
		}
		else
			break;
	}
	this->WriteChannelReg(MAINT_WDATA, data);
	return SRIO_API_SUCCESS;
#endif
}

void  SRIO::MaintReset()
{
	this->WriteChannelReg(MAINT_RESET, 0x55AAAA55);
	MicroTimer::MicroDelay(10000);
}
