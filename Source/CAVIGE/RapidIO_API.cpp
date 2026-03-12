#include"../../Include/RapidIO_API.h"


extern int __stdcall SRIO_EnumDevice(pDevNode_st* ppDevList)
{
	return 0;
}


extern void __stdcall SRIO_FreeDevList(pDevNode_st pDevList)
{

}

extern int __stdcall SRIO_AttachDevice(const pDevNode_st pDevInfo, HANDLE* pHandleDev)
{

	return RES_SUCCESS;
}


extern int __stdcall SRIO_DetachDevice(HANDLE hDev)
{

	return RES_SUCCESS;
}