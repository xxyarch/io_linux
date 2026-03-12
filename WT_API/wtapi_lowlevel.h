#ifndef _WTAPI_LOWLEVEL_H_
#define _WTAPI_LOWLEVEL_H_


#include "wtapi_type.h"


#ifdef __cplusplus
extern "C" {
#endif

// typedef  int( *WT_UserHandle)(UINT nDevice);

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

UINT Wtdriver_Open(UINT nDevIdx);
void Wtdriver_Close(UINT nDevIdx);
void Wtdriver_Read_PciConfig(UINT nDevIdx, PPCI_CONFIG_HEADER_0 pci_config);
PVOID Wtdriver_GetMapAddress(UINT nDevIdx, UINT PCI_BAR);
LONGLONG Wtdriver_GetPhyAddress(UINT nDevIdx);
PVOID Wtdriver_GetDMAMemoryAddress(UINT nDevIdx);
ULONG Wtdriver_Malloc_DMA_Length(UINT nDevIdx, ULONG uDMABUFLength, ULONG uBitWidth);

#ifdef __cplusplus 
}
#endif

#endif	//_WTAPI_LOWLEVEL_H_

