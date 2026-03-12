#ifndef _WTAPI_LOWLEVEL_H_
#define _WTAPI_LOWLEVEL_H_

//#define INITGUID

//#include <DriverSpecs.h>
//#include <windows.h>
//#include <winioctl.h>
//#include <strsafe.h>
//#include <setupapi.h>
//#include <stdio.h>
//#include <stdlib.h>
//#include <time.h>

//#include "public.h"
//#include "wtapi_type.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef  int(__stdcall *WT_UserHandle)(UINT nDevice);

typedef struct _PCI_CONFIG_HEADER_0
{
		USHORT	VendorID;
		USHORT	DeviceID;
		USHORT	Command;
		USHORT	Status;
		UCHAR	RevisionID;
		UCHAR	ProgIf;
		UCHAR	SubClass;
		UCHAR	BaseClass;
		UCHAR	CacheLineSize;
		UCHAR	LatencyTimer;
		UCHAR	HeaderType;
		UCHAR	BIST;
		ULONG	BaseAddresses[6];
		ULONG	CardBusCISPtr;
		USHORT	SubsystemVendorID;
		USHORT	SubsystemID;
		ULONG	ROMBaseAddress;
		ULONG	Reserved2[2];
		UCHAR	InterruptLine;
		UCHAR	InterruptPin;
		UCHAR	MinimumGrant;
		UCHAR	MaximumLatency;

		UINT PMCap;
		UINT PMCSR;
		UINT MSICap;
		UINT AddrLow;
		UINT AddrUper;
		UINT MsgData;
		UINT MaskBits;
		UINT PendingBits;
		UINT PECap;
		UINT PCIExpress;
		UINT DeviceStatus;
		UINT PCIELink;
		UINT LinkStatus;
}PCI_CONFIG_HEADER_0,*PPCI_CONFIG_HEADER_0;

UINT	__stdcall Wtdriver_Open(UINT nDevIdx);
void	__stdcall Wtdriver_CreateEvent(UINT nDevIdx);
void	__stdcall Wtdriver_Close(UINT nDevIdx);
void	__stdcall Wtdriver_Read_PciConfig(UINT nDevIdx, PPCI_CONFIG_HEADER_0 pci_config);
UINT	__stdcall Wtdriver_IrqClean(UINT nDevIdx, UINT uBAR, UINT uOffset, UINT uValue);
UINT	__stdcall Wtdriver_IrqEnable(UINT nDevIdx);
UINT	__stdcall Wtdriver_IrqDisable(UINT nDevIdx);
void	__stdcall Wtdriver_Clear_IrqCount(UINT nDevIdx);
UINT	__stdcall Wtdriver_Read_IrqCount(UINT nDevIdx);
void	__stdcall Wtdriver_Set_m_Ready(UINT nDevIdx);
UINT	__stdcall Wtdriver_Get_m_Ready(UINT nDevIdx);
UINT	__stdcall Wtdriver_SetUserHandle(UINT nDevIdx, WT_UserHandle hUser);
UINT	__stdcall Wtdriver_UnSetUserHandle(UINT nDevIdx, WT_UserHandle hUser);
PVOID	__stdcall Wtdriver_GetMapAddress(UINT nDevIdx, UINT PCI_BAR);
UINT	__stdcall Wtdriver_Memory_Read(UINT nDevIdx, PVOID ptr, UINT ofs, UINT num, UINT PCI_BAR);
UINT	__stdcall Wtdriver_Memory_Write(UINT nDevIdx, PVOID ptr, UINT ofs, UINT num, UINT PCI_BAR);
UINT	__stdcall Wtdriver_IoPort_Read(UINT nDevIdx, PVOID ptr, UINT ofs, UINT num, UINT PCI_BAR);
UINT	__stdcall Wtdriver_IoPort_Write(UINT nDevIdx, PVOID ptr, UINT ofs, UINT num, UINT PCI_BAR);
UINT	__stdcall Wtdriver_DMA_Read(UINT nDevIdx, void *buf, UINT offset, UINT num);
UINT	__stdcall Wtdriver_DMA_Write(UINT nDevIdx, void *buf, UINT offset, UINT num);
UINT	__stdcall Wtdriver_Set_PhyAddress(UINT nDevIdx);
LONGLONG	__stdcall Wtdriver_GetPhyAddress(UINT nDevIdx);
PVOID   __stdcall Wtdriver_GetDMAMemoryAddress(UINT nDevIdx);
ULONG   __stdcall Wtdriver_Malloc_DMA_Length(UINT nDevIdx, ULONG uDMABUFLength, ULONG uBitWidth);

#ifdef __cplusplus 
}
#endif

#endif	//_WTAPI_LOWLEVEL_H_

