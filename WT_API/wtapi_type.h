#ifndef __WTAPI_TYPE_H
#define __WTAPI_TYPE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef void* PVOID;
typedef unsigned char UCHAR;
typedef unsigned short USHORT;
typedef unsigned int UINT; 
typedef long long LONGLONG;
typedef unsigned long ULONG; 

// typedef 

typedef  int(*WT_UserHandle)(UINT nDevice);

#define  WT_SUCCESS									((UINT)0)
#define  WT_UNSUCCESS								((UINT)(-1))
#define  WT_BAD_DEVICE_ID							((UINT)(183))

#define  ENABLE										1
#define  DISABLE									0


#define  PCIBAR0									0
#define  PCIBAR1									1
#define  PCIBAR2									2
#define  PCIBAR3									3
#define  PCIBAR4									4
#define  PCIBAR5									5

#define START_BOARD_TYPE
#define WT_PCI642_NO_BOARD							0x00
#define WT_PCIE_NO_BOARD							0x00
#define WT_PCI9054_NO_BOARD							0x00
#define WT_PCI642_INVALID_SUBID						0xFF

#define WT_PCI642_ARINC429_16TR						0x01
#define WT_CPCI642_1553B							0x02
#define WT_PCI642_DATABUS							0x03
#define WT_PCI642_MULTI_IO_S04						0x04
#define WT_PCI642_1553B								0x05
#define WT_PCI642_485_S01							0x06
#define WT_PCI642_SCDR								0x07
#define WT_PCI642_ARINC453							0x08
#define WT_PCI642_LVDS								0x09
#define WT_PCI642_ARINC429_RS422					0x0A
#define WT_PCI642_ARINC708							0x0B
#define WT_PMC642_HDLC								0x0C
#define WT_PCI642_ARINC429_M						0x0D
#define WT_PXI642_1553B								0x0E
#define WT_PCI642_RS422_16TR						0x0F
#define WT_PCI642_RS422_32R							0x10
#define WT_PCI642_G950_IO							0x11
#define WT_PCI642_G950_PRES							0x12
#define WT_PCI642_G950_DA							0x13
#define WT_PCI642_ARINC429_32R						0x14
#define WT_PXI642_ARINC429_16TR						0x15
#define WT_PCI642_429_422_LVDS_16TR					0x16
#define WT_PCI642_ANALOG_IO							0x17
#define WT_PCI642_RS485_LVDS_SO1                    0x19
#define WT_PCI9054_DIO_96                           0x21
#define WT_SMK_DATABUS                              0x23
#define WT_PCI642_FV					            0x24

#define WT_CPCI642_LVDS_FLASH_12TR					0x26
#define WT_CPCI642_LVDS_FLASH_12TR_SUB				0x01
#define WT_CPCI642_OCIO_192CH				 	    0x27
#define WT_CPCI642_OCIO_192CH_SUB 				    0x00

#define WT_CPCI642_Multi_Func						0x80
#define WT_CPCI642_1553B_CAN						0x81
#define WT_CPCI642_DA180							0x82
#define WT_CPCI642_RS422_96R_44T					0x83
#define WT_CPCI642_Pulse_width_Measurement			0x84
#define WT_CPCI9054_batterypower                    0x85
#define WT_CPCI9054_elec_curr						0x86
#define WT_CPCI642_LVDS_96R_44T						0x87
#define WT_CPCI642_AD96								0x88
#define WT_804_LVDS									0x29
#define WT_804_LVDS_SUB								0x01
#define WT_LVDS_DTS_S03								0x8B
#define WT_LVDS_DTS_S03_SUB							0x01
#define WT_CPCI_LVDS_S09							0x56

#define WT_PCIE_2711								0x01
#define WT_PCIE4_TLK2711_2							0x0A
#define WT_PCIE4_TLK2711_2_C2						0x0B
#define WT_PCIE_DTSTE_S01							0x0C
#define WT_PCIE_LDPC								0x0D
#define WT_PCIE_SPSD_S02							0x0F
#define WT_PCIE_ACMIT_FC							0x11
#define WT_PCIE_ACMIT_1553							0x12
#define WT_PCIE_1553_3M								0x15
#define WT_EPC_RE_S01								0x07
#define WT_PCIE_EPC_RE_GTX							0x09
#define WT_PCIE_FC									0x03
#define WT_PCIE_FDCS_FC1							0x05
#define WT_PCIE_FDCS_CB								0x06
#define WT_PCIE_TCTM_S01                            0x0E
#define WT_CPCI642_RS422							0x29
#define WT_CPCI642_RS422_SUB						0x02
#define WT_CPCI642_LVDS								0x29
#define WT_CPCI642_LVDS_SUB							0x03
#define WT_CPCI9054_AD128							0x41
#define	WT_CPCI642_OCIO128F_S01						0x49
#define WT_CPCI642_OCIO128F_S01_SUB 			    0x00
#define WT_PXI_RS422_S24							0x9E
#define WT_PXI_RS422_S24_SUB						0x00
#define WT_PXI_RS422_S24_C2							0x9E
#define WT_PXI_RS422_S24_C2_SUB						0x01
#define WT_PXI_OC_32        						0x9F
#define WT_PCI_485_S05								0X31
#define WT_PCI_A422									0X90
#define WT_CPCI642_ICU								0x52
#define WT_PCIE_LVDS_RS422							0x08
#define WT_PCIE_LVDS_S01							0x0F
#define WT_PCIE_LVDS_S01_SUB						0x00
#define WT_PCIE_LVDS_S01_C2							0x0F
#define WT_PCIE_LVDS_S01_C2_SUB						0x01
#define WT_PCIE_4SFP								0x81
#define WT_PXIE_FC_M								0x1F
#define WT_SPSD_S04                                 0x00
#define END_BOARD_TYPE

#ifdef __cplusplus
}
#endif

#endif