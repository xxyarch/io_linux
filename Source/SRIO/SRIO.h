#ifndef __SRIO_COM_H
#define __SRIO_COM_H

// 功能调试宏定义
//#define _PRINT_DMA_DATA_
//#define _NREAD_TIME_DEBUG_
#define _RATE_DRP_DEBUG_

// 数据上行采用中断模式还是查询模式
#define _DATA_INTERRUPT_MODE_
//时间戳校验
//#define _TIMETAG_CHECK_

// 每个下行包硬件发送次数
//#define   _PACKET_HW_TIMES_    1


#include <stdio.h>
#include <stdarg.h>
#include <direct.h>
#include "../CircularBuffer/CircularBuffer.h"
#include"../../Include/WTAPI_SRIO_COM.h"
#include "../../Library/wtapi_lowlevel/wtapi_lowlevel.h"
#include "../SPIFlash/QSPI.h"
#include"../XADC/XADC.h"
#include"../XIIC/XIIC.h"
#include"../MicroDelay/MicroTimer.h"
#include"../UltraMem/UltraMem.h"
#include"../SysMutex/SysMutex.h"

#include"../Version.h"
#include<atomic>
#include<thread>
#include<memory>
#include<map>
#if defined(_WIN32)
#pragma comment(lib, "ws2_32.lib")
#endif // (WIN32)

/****************************************** 设备ID信息  ***********************************************/
#define SRIO_VEN_ID       0x5754
#define SRIO_DEV_ID       0x4344
#define SRIO_REV_ID       0x30

/****************************************** DMA空间划分 ***********************************************/
// 注意 DMA空间大小必须4K对齐,以下是空间大小默认值
#define		SRIO_INITIATOR_DMA_SIZE     0x100000U		//1M
#define		SRIO_TARGET_DMA_SIZE		0x100000U		//1M
#define		SRIO_RX_DMA_SIZE			0x200000U		//2M

#define		SRIO_DMA_SIZE          (SRIO_INITIATOR_DMA_SIZE+SRIO_TARGET_DMA_SIZE+SRIO_RX_DMA_SIZE)
// 偏移地址
#define     PCIE_BASE_FLASH           ((UINT32)(0x00003000))   ///< AXI QSPI Flash
#define     PCIE_BASE_XADC            ((UINT32)(0x00004000))   ///< XADC
#define     PCIE_BASE_CDCM            ((UINT32)(0x00005000))   ///< AXI QSPI Flash
#define     PCIE_BASE_IIC0            ((UINT32)(0x00006000))   ///< AXI IIC
#define     PCIE_BASE_IIC1            ((UINT32)(0x00007000))   ///< AXI IIC
// 线速率寄存器值定义
#define RATE_1_250_GBPS      (0x0)    // 1.250Gbps
#define RATE_2_500_GBPS      (0x1)    // 2.500Gbps
#define RATE_3_125_GBPS      (0x2)    // 3.125Gbps
#define RATE_5_000_GBPS      (0x3)    // 5.000Gbps
#define RATE_6_250_GBPS      (0x4)    // 6.250Gbps

//pcie通用寄存器
#define		TEST_REG		((UINT32)(0x00000000))
#define		WTCD			((UINT32)(0x00000004))
#define		TYPE_CODE		((UINT32)(0x00000008))
#define		HOST_GPIO		((UINT32)(0x00000034))
#define		FPGA_VER		((UINT32)(0x00000038))
#define		VER_DATE_SN0	((UINT32)(0x0000003C))
#define		VER_DATE_SN1	((UINT32)(0x00000040))
#define		BoardGA			((UINT32)(0x00000044))
#define		SOFT_REG_RST	((UINT32)(0x00000048))
#define		IRQ_EN			((UINT32)(0x00000080))
#define		CH_IRQ_EN		((UINT32)(0x00000084))
/*Bit[31:0]：0~31号中断使能，1表示使能，0禁止
Bit[5]：SRIO通道1NREAD中断使能
Bit[4]：SRIO通道1门铃中断使能
Bit[3]：SRIO通道1DMA上传数据中断使能
Bit[2]：SRIO通道0NREAD中断使能
Bit[1]：SRIO通道0门铃中断使能
Bit[0]：SRIO通道0DMA上传数据中断使能*/

#define		CH_IRQ_STATUS	((UINT32)(0x00000088))
/*Bit[31:0]: 0~31号中断标志，1表示发生中断，0表示未发生中断。
Bit[5]：SRIO通道1NREAD中断标志
Bit[4]：SRIO通道1门铃中断标志
Bit[3]：SRIO通道1DMA上传数据中断标志
Bit[2]：SRIO通道0NREAD中断标志
Bit[1]：SRIO通道0门铃中断标志
Bit[0]：SRIO通道0DMA上传数据中断标志*/
#define		CH_IRQ_CLR		((UINT32)(0x0000008C))
#define		INT0_Count		((UINT32)(0x000000B0))
#define		INT1_Count		((UINT32)(0x000000B4))
#define		WORK_TIME		((UINT32)(0x00000130))
#define		POWER_TIME		((UINT32)(0x00000134))
#define		DDR_INIT_COM	((UINT32)(0x00000138))
#define		WORK_TEMP		((UINT32)(0x00004C00))
#define		WORK_VCC		((UINT32)(0x00004C04)) 

#define		SRIO_CTRL_CLB_SECTION		((UINT32)(0x0000C000))

#define		SRIO_TEST_REG  				(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000000))	///< RW 读写测试寄存器
/*!
设置CDCM芯片复位
Bit[31:0]{32'h55AAAA55(RST拉低,复位)，32'h11223344(RST拉高，解复位)}
*/
#define		SRIO_CDCM_RST               (SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000004))
#define		SRIO_CDCM_LOCK              (SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000008))
#define		SRIO_CHANNEL_NUM            (SRIO_CTRL_CLB_SECTION | (UINT32)(0x0000000C))
#define		SRIO_STATUS0				(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000010))
#define		SRIO_CONFIG_DONE0			(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000014))
#define		SRIO_RATE0					(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000018))
#define		SRIO_REFCLKSEL0				(SRIO_CTRL_CLB_SECTION | (UINT32)(0x0000001C))
#define		SRIO_DRP_CTRL0				(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000020))
#define		SRIO_DRP_CTRL_DONE0			(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000024))
#define		SRIO_DRP_CTRL_RDDATA0		(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000028))
#define		SRIO_STATUS1				(SRIO_CTRL_CLB_SECTION | (UINT32)(0x0000002C))
#define		SRIO_CONFIG_DONE1			(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000030))
#define		SRIO_RATE1					(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000034))
#define		SRIO_REFCLKSEL1				(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000038))
#define		SRIO_DRP_CTRL1				(SRIO_CTRL_CLB_SECTION | (UINT32)(0x0000003C))
#define		SRIO_DRP_CTRL_DONE1			(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000040))
#define		SRIO_DRP_CTRL_RDDATA1		(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000044))
/*!
	Bit[1:0]: 00 本地，01:B码格林威治，10:B码北京时间，11:计数器。
*/
#define		SRIO_TIME_MODE  		    (SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000048))	// 设置时间来源
#define		SRIO_TIME_RTC_H  		    (SRIO_CTRL_CLB_SECTION | (UINT32)(0x0000004C))	// 设置时间(00YYMMDD)
#define		SRIO_TIME_RTC_L  		    (SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000050))	// 设置时间(00HHMMSS)
#define		SRIO_TIME_CNT_EN  		    (SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000054))	// Bit[0]计数器使能
#define		SRIO_RESET_IP0  		    (SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000058))
#define		SRIO_RESET_IP1  		    (SRIO_CTRL_CLB_SECTION | (UINT32)(0x0000005C))
#define		TIME_TAG_0  				(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000060))	//系统时间戳[31:0]位
#define		TIME_TAG_1  				(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000064))	//系统时间戳[63:32]位
#define		TIME_TAG_2  				(SRIO_CTRL_CLB_SECTION | (UINT32)(0x00000068))	//{16’b0,系统时间戳[79:64]位}
/*********************************************通道控制寄存器************************************************/
// SRIO 通道控制寄存器片区 每个通道64KB 
#define		SRIO_CTRL_CH_SECTION		((UINT32)(0x00010000))
#define     SRIO_CTRL_SECTION_SIZE		((UINT32)(0x00010000))
#define     SRIO_CTRL_SECTION_BASE		SRIO_CTRL_CH_SECTION
#define		CTRL_SECTION(ch)			(SRIO_CTRL_SECTION_BASE + (SRIO_CTRL_SECTION_SIZE*(ch)))



#define		SRIO_CH_TEST_REG  		    ((UINT32)(0x0000000))	//SRIO通道读写测试寄存器
#define		SRIO_SOFT_RESET 		    ((UINT32)(0x0000004))	//写0xFFFF_FFFF执行通道软件复位
/*!
Bit[0]{1'B0-模块插入，1'B1-模块拔出}
Bit[1]{1'B0-模块故障，1'B1-模块正常}
*/
#define		SRIO_QSFP_STATUS			((UINT32)(0x00000008))
/*!
SRIO状态
Bit[0]{link状态，1'B1=link，1'B0=un-link}
Bit[1]{port状态，1'B1=ok，1'B0=error}
Bit[2]{port错误，1'B1=error，1'B0=no error}
Bit[3]{link宽度，1'B1= X1，1'B0=others}
Bit[4]{lock时钟，1'B1= 锁定，1'B0=失锁}
Bit[15:5]{11'D0}
Bit[31:16]{速率，
[X1/1.25]16'h11，[X1/2.5]16'h12，[X1/3.125]16'h13，[X1/5]16'h15，[X1/6.25]16'h16,
[X2/1.25]16'h21，[X2/2.5]16'h22，[X2/3.125]16'h23，[X2/5]16'h25，[X2/6.25]16'h26，
[X4/1.25]16'h41，[X4/2.5]16'h42，[X4/3.125]16'h43，[X4/5]16'h45，[X4/6.25]16'h464}
*/
#define		SRIO_STATUS					((UINT32)(0x0000000C))	// 只读 SRIO状态

#define		SRIO_ID						((UINT32)(0x00000010))	// 只读 Bit[15:0]{本地ID}
#define		SRIO_PORT_EN				((UINT32)(0x00000014))	// 写1：使能 写0：不使能 
#define		SRIO_PORT_TIME				((UINT32)(0x00000018))	// 只读 总线端口使用时长，端口使能开始按秒累加，不可清零

///////////////////////////////////////////////////////////////////////
// 通信寄存器 DMA reg
#define		DMA_DOWN_START_ADDR0_INITIATOR					((UINT32)(0x00001000))
#define		DMA_DOWN_SIZE0_INITIATOR						((UINT32)(0x00001004))
#define		DMA_DOWN_CW_OFFSET0_INITIATOR					((UINT32)(0x00001008))
#define		DMA_DOWN_CR_OFFSET0_INITIATOR					((UINT32)(0x0000100C))
#define		DMA_DOWN_BW_CURR0_INITIATOR						((UINT32)(0x00001010))
#define		DMA_DOWN_BW_MAX0_INITIATOR						((UINT32)(0x00001014))
#define		DMA_DOWN_START_ADDR1_TARGET						((UINT32)(0x00001018))
#define		DMA_DOWN_SIZE1_TARGET							((UINT32)(0x0000101C))
#define		DMA_DOWN_CW_OFFSET1_TARGET						((UINT32)(0x00001020))
#define		DMA_DOWN_CR_OFFSET1_TARGET						((UINT32)(0x00001024))
#define		DMA_DOWN_BW_CURR1_TARGET						((UINT32)(0x00001028))
#define		DMA_DOWN_BW_MAX1_TARGET							((UINT32)(0x0000102C))
#define		DMA_UP_START_ADDR								((UINT32)(0x00001030))
#define		DMA_UP_SIZE										((UINT32)(0x00001034))
#define		DMA_UP_CW_OFFSET								((UINT32)(0x00001038))
#define		DMA_UP_CR_OFFSET								((UINT32)(0x0000103C))
#define		DMA_UP_BW_CURR									((UINT32)(0x00001040))
#define		DMA_UP_BW_MAX									((UINT32)(0x00001044))
#define		DMA_UP_TIMER									((UINT32)(0x00001048))

#define		SRIO_SOFT_EN									((UINT32)(0x00002000))
/*SRIO透传使能
Bit[1] 0：接收透传不使能；1：接收透传使能
Bit[0] 0：发送透传不使能；1：发送透传使能*/

#define		SRIO_SOFT_RESP_EN								((UINT32)(0x00002004))//SRIO软件回复包使能,Bit[0] 0：不使能；1：使能

#define		SRIO_RX_EN										((UINT32)(0x00002008))//SRIO通信接收使能,  Bit[0] 0：不使能；1：使能

/*Bit[23:16]:门铃缓存数量
Bit[1] 0：门铃FIFO非满信号；1：门铃FIFO满信号
Bit[0] 0：门铃FIFO非空信号；1：门铃FIFO空信号*/
#define		TARGET_DBL_FIFO_STATUS							((UINT32)(0x0000200C))

/*Bit[31:15] Dest ID
Bit[15:0 ]:Src ID*/
#define		TARGET_DBL_ID									((UINT32)(0x00002010))

/*Bit[31:15] 未定义，返回全0
Bit[15:0 ]:接收门铃数据*/
#define		TARGET_DBL_INFO									((UINT32)(0x00002014))

#define		TARGET_DBL_TIME_TAG_0							((UINT32)(0x00002018))//门铃接收时间戳[31:0]位
#define		TARGET_DBL_TIME_TAG_1							((UINT32)(0x0000201C))//门铃接收时间戳[63:32]位
#define		TARGET_DBL_TIME_TAG_2							((UINT32)(0x00002020))//门铃接收时间戳[79:64]位

#define		TARGET_DBL_OVERFLOW_CNT							((UINT32)(0x00002024))//Bit[31:0]门铃溢出统计

/*Bit[23:16]:NREAD 缓存数量
Bit[1] 0：NREAD FIFO非满信号；1：NREAD FIFO满信号
Bit[0] 0：NREAD FIFO非空信号；1：NREAD FIFO空信号*/
#define		TARGET_NR_FIFO_STATUS							((UINT32)(0x00002028))

/*Bit[31:15] Dest ID
Bit[15:0 ]:Src ID*/
#define		TARGET_NR_ID									((UINT32)(0x0000202C))

#define		TARGET_NR_ADDR_L								((UINT32)(0x00002030))

/*Bit[23:11] NREAD读长度，单位字节
Bit[11:10] NREAD PRIO[1:0]位
Bit[9:2] NREAD SRCTID[7:0]位
Bit[1:0] NREAD ADDR高[33:32]位*/
#define		TARGET_NR_L_P_T_A								((UINT32)(0x00002034))

#define		TARGET_NR_TIME_TAG_0							((UINT32)(0x00002038))//nread接收时间戳[31:0]位
#define		TARGET_NR_TIME_TAG_1							((UINT32)(0x0000203C))//nread接收时间戳[63:32]位
#define		TARGET_NR_TIME_TAG_2							((UINT32)(0x00002040))//nread接收时间戳[79:64]位

#define		TARGET_NR_OVERFLOW_CNT							((UINT32)(0x00002044))//NRead溢出统计

#define		SRIO_TX_BW_CURR									((UINT32)(0x00002048))//SRIO发送当前带宽
#define		SRIO_TX_BW_MAX									((UINT32)(0x0000204C))//SRIO发送最大带宽
#define		SRIO_TX_CNT										((UINT32)(0x00002050))//SRIO发送数据包统计
#define		SRIO_TX_BW_EN									((UINT32)(0x00002054))
/*SRIO发送带宽统计使能
Bit[0] 0：不使能；1：使能*/
#define		SRIO_TX_BYTE_CNT								((UINT32)(0x00002058))//SRIO发送带宽统计使能时FPGA开始统计发送数据字节数（单位字节）
#define		SRIO_RX_BW_CURR									((UINT32)(0x0000205C))//SRIO接收当前带宽
#define		SRIO_RX_BW_MAX									((UINT32)(0x00002060))//SRIO接收最大带宽
#define		SRIO_RX_CNT										((UINT32)(0x00002064))//SRIO接收数据包统计
#define		SRIO_RX_BW_EN									((UINT32)(0x00002068))
/*SRIO接收带宽统计使能
Bit[0] 0：不使能；1：使能*/
#define		SRIO_RX_BYTE_CNT								((UINT32)(0x0000206C))//SRIO发送带宽统计使能时FPGA开始统计接收数据字节数（单位字节）
#define		SRIO_SOFT_RXCNT									((UINT32)(0x00002070))//接收INITIATOR/TARGE透传数据包统计
#define		SRIO_SOFT_OVERFLOW_RXCNT						((UINT32)(0x00002074))//接收INITIATOR/TARGE透传数据包溢出统计
#define		SRIO_NREAD_RXCNT								((UINT32)(0x00002078))//接收INITIATOR NREAD回复数据包统计
#define		SRIO_NREAD_OVERFLOW_RXCNT						((UINT32)(0x0000207C))//接收INITIATOR NREAD回复数据包溢出统计
#define		SRIO_WRITE_RXCNT								((UINT32)(0x00002080))//接收TARGE NWRITE\NWRITE_R\SWRITE数据包统计
#define		SRIO_WRITE_OVERFLOW_RXCNT						((UINT32)(0x00002084))//接收TARGE NWRITE\NWRITE_R\SWRITE数据包溢出统计
#define		SRIO_MSG_RXCNT									((UINT32)(0x00002088))//接收TARGE Message数据包统计
#define		SRIO_MSG_OVERFLOW_RXCNT							((UINT32)(0x0000208C))//接收TARGE Message数据包溢出统计
#define		SRIO_DS_RXCNT									((UINT32)(0x00002090))//接收TARGE DataStream数据包统计
#define		SRIO_DS_OVERFLOW_RXCNT							((UINT32)(0x00002094))//接收TARGE DataStream数据包溢出统计
#define		SRIO_IO_TXCNT									((UINT32)(0x00002098))//SRIO直连监控发送数据包统计
#define		SRIO_IO_OVERFLOW_TXCNT							((UINT32)(0x0000209C))//SRIO直连监控发送数据包溢出统计
#define		SRIO_IO_RXCNT									((UINT32)(0x000020A0))//SRIO直连监控接收数据包统计
#define		SRIO_IO_OVERFLOW_RXCNT							((UINT32)(0x000020A4))//SRIO直连监控接收数据包溢出统计
#define		SRIO_SPEC_RXCNT									((UINT32)(0x000020A8))//SRIO分光监控接收数据包统计
#define		SRIO_SPEC_OVERFLOW_RXCNT						((UINT32)(0x000020AC))//SRIO分光监控接收数据包溢出统计
#define		TX_NRD_REQ_CNT									((UINT32)(0x000020B0))//发送NREAD数据包统计
#define		TX_DB_REQ_CNT									((UINT32)(0x000020B4))//发送DOORBELL数据包统计
#define		TX_NW_REQ_CNT									((UINT32)(0x000020B8))//发送NWRITE数据包统计
#define		TX_NWR_REQ_CNT									((UINT32)(0x000020BC))//发送NWRITE_R数据包统计
#define		TX_SW_REQ_CNT									((UINT32)(0x000020C0))//发送SWRITE数据包统计
#define		TX_MSG_REQ_CNT									((UINT32)(0x000020C4))//发送MESSAGE数据包统计
#define		TX_DS_REQ_CNT									((UINT32)(0x000020C8))//发送DATA_STREAM数据包统计
#define		TX_NWR_DB_RESP_CNT								((UINT32)(0x000020CC))//发送NW_R或者DOORBELL回复数据包统计
#define		TX_MSG_RESP_CNT									((UINT32)(0x000020D0))//发送MSG回复数据包统计
#define		TX_NRD_RESP_CNT									((UINT32)(0x000020D4))//发送NREAD回复数据包统计
#define		RX_NRD_REQ_CNT									((UINT32)(0x000020D8))//接收NREAD数据包统计
#define		RX_DB_REQ_CNT									((UINT32)(0x000020DC))//接收DOORBELL数据包统计
#define		RX_NW_REQ_CNT									((UINT32)(0x000020E0))//接收NWRITE数据包统计
#define		RX_NWR_REQ_CNT									((UINT32)(0x000020E4))//接收NWRITE_R数据包统计
#define		RX_SW_REQ_CNT									((UINT32)(0x000020E8))//接收SWRITE数据包统计
#define		RX_MSG_REQ_CNT									((UINT32)(0x000020EC))//接收MESSAGE数据包统计
#define		RX_DS_REQ_CNT									((UINT32)(0x000020F0))//接收DATA_STREAM数据包统计
#define		RX_NWR_DB_RESP_CNT								((UINT32)(0x000020F4))//接收NW_R或者DOORBELL回复数据包统计
#define		RX_MSG_RESP_CNT									((UINT32)(0x000020F8))//接收MSG回复数据包统计
#define		RX_NRD_RESP_CNT									((UINT32)(0x000020FC))//接收NREAD回复数据包统计
///////////////////////////////////////////////////////////////////////
// 维护寄存器

#define		MAINT_WADDR										((UINT32)(0x00003000))
#define		MAINT_WDATA										((UINT32)(0x00003004))
#define		MAINT_RADDR										((UINT32)(0x00003008))
#define		MAINT_RDATA										((UINT32)(0x0000300C))
#define		MAINT_WR_RD_DONE								((UINT32)(0x00003010))
#define		MAINT_RESET										((UINT32)(0x00003014))

/***********************************************直连监控寄存器**************************************************/
/*
Bit[13]：0：第4组触发条件无效 1：第4组触发条件有效
Bit[12]：0：第3组触发条件无效 1：第3组触发条件有效
Bit[11]：0：第2组触发条件无效 1：第2组触发条件有效
Bit[10]：0：第1组触发条件无效 1：第1组触发条件有效
Bit[9]：0：第4组过滤条件无效 1：第4组过滤条件有效
Bit[8]：0：第3组过滤条件无效 1：第3组过滤条件有效
Bit[7]：0：第2组过滤条件无效 1：第2组过滤条件有效
Bit[6]：0：第1组过滤条件无效 1：第1组过滤条件有效
Bit[5]: 数据包单次触发使能，0：不使能  1：使能（FPGA单次触发完成后写0）
Bit[4]: 数据包触发模式，    0：连续触发1：单次
Bit[3]: 数据包触发开关      0：不触发  1：触发
Bit[2]：数据包过滤模式      0：符合条件的上传 1：符合条件的过滤不上传（过滤开关为1）
Bit[1]：数据包过滤开关      0：不过滤全部上传 1：过滤
Bit[0]：数据包总监控使能    0：禁止监控 1：使能监控
*/

#define		MON_OFFSET	0x100	//发送是0x4000 接收0x4100


#define		MON_ENABLE									((UINT32)(0x00004000))
#define		MON_TRIG_DEEP								((UINT32)(0x00004004))
//第一组
#define		FILTER_ID_MASK0								((UINT32)(0x00004008))/*过滤功能（第1组）
																											源ID和目的ID掩码
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		FILTER_HEADER_DW1_MASK0						((UINT32)(0x0000400C))//过滤功能（第1组）HELLO FTYPE Packet Format Header DW1 掩码
#define		FILTER_HEADER_DW2_MASK0						((UINT32)(0x00004010))//过滤功能（第1组）HELLO FTYPE Packet Format Header DW2 掩码
#define		FILTER_ID_VALUE0							((UINT32)(0x00004014))/*过滤功能（第1组）
																											源ID和目的ID比较值
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		FILTER_HEADER_DW1_VALUE0					((UINT32)(0x00004018))//过滤功能（第1组）HELLO FTYPE Packet Format Header DW1 比较值
#define		FILTER_HEADER_DW2_VALUE0					((UINT32)(0x0000401C))//过滤功能（第1组）HELLO FTYPE Packet Format Header DW2 比较值

//第二组
#define		FILTER_ID_MASK1								((UINT32)(0x00004020))/*过滤功能（第2组）
																											源ID和目的ID掩码
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		FILTER_HEADER_DW1_MASK1						((UINT32)(0x00004024))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW1 掩码
#define		FILTER_HEADER_DW2_MASK1						((UINT32)(0x00004028))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW2 掩码
#define		FILTER_ID_VALUE1							((UINT32)(0x0000402C))/*过滤功能（第2组）
																											源ID和目的ID比较值
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		FILTER_HEADER_DW1_VALUE1					((UINT32)(0x00004030))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW1 比较值
#define		FILTER_HEADER_DW2_VALUE1					((UINT32)(0x00004034))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW2 比较值

//第三组
#define		FILTER_ID_MASK2								((UINT32)(0x00004038))/*过滤功能（第3组）
																											源ID和目的ID掩码
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		FILTER_HEADER_DW1_MASK2						((UINT32)(0x0000403C))//过滤功能（第3组）HELLO FTYPE Packet Format Header DW1 掩码
#define		FILTER_HEADER_DW2_MASK2						((UINT32)(0x00004040))//过滤功能（第3组）HELLO FTYPE Packet Format Header DW2 掩码

#define		FILTER_ID_VALUE2							((UINT32)(0x00004044))/*过滤功能（第3组）
																											源ID和目的ID比较值
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		FILTER_HEADER_DW1_VALUE2					((UINT32)(0x00004048))//过滤功能（第3组）HELLO FTYPE Packet Format Header DW1 比较值
#define		FILTER_HEADER_DW2_VALUE2					((UINT32)(0x0000404C))//过滤功能（第3组）HELLO FTYPE Packet Format Header DW2 比较值
//第四组
#define		FILTER_ID_MASK3								((UINT32)(0x00004050))/*过滤功能（第4组）
																											源ID和目的ID掩码
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		FILTER_HEADER_DW1_MASK3						((UINT32)(0x00004054))//过滤功能（第4组）HELLO FTYPE Packet Format Header DW1 掩码
#define		FILTER_HEADER_DW2_MASK3						((UINT32)(0x00004058))//过滤功能（第4组）HELLO FTYPE Packet Format Header DW2 掩码

#define		FILTER_ID_VALUE3							((UINT32)(0x0000405C))/*过滤功能（第4组）
																											源ID和目的ID比较值
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		FILTER_HEADER_DW1_VALUE3					((UINT32)(0x00004060))//过滤功能（第4组）HELLO FTYPE Packet Format Header DW1 比较值
#define		FILTER_HEADER_DW2_VALUE3					((UINT32)(0x00004064))//过滤功能（第4组）HELLO FTYPE Packet Format Header DW2 比较值

/***********************************************触发寄存器**************************************************/
//第一组
#define		TRIG_ID_MASK0								((UINT32)(0x00004068))/*触发功能（第1组）
																											源ID和目的ID掩码
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		TRIG_HEADER_DW1_MASK0						((UINT32)(0x0000406C))//过滤功能（第1组）HELLO FTYPE Packet Format Header DW1 掩码
#define		TRIG_HEADER_DW2_MASK0						((UINT32)(0x00004070))//过滤功能（第1组）HELLO FTYPE Packet Format Header DW2 掩码
#define		TRIG_ID_VALUE0								((UINT32)(0x00004074))/*触发功能（第1组）
																											源ID和目的ID比较值
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		TRIG_HEADER_DW1_VALUE0						((UINT32)(0x00004078))//过滤功能（第1组）HELLO FTYPE Packet Format Header DW1 比较值
#define		TRIG_HEADER_DW2_VALUE0						((UINT32)(0x0000407C))//过滤功能（第1组）HELLO FTYPE Packet Format Header DW2 比较值

//第二组
#define		TRIG_ID_MASK1								((UINT32)(0x00004080))/*触发功能（第2组）
																											源ID和目的ID掩码
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		TRIG_HEADER_DW1_MASK1						((UINT32)(0x00004084))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW1 掩码
#define		TRIG_HEADER_DW2_MASK1						((UINT32)(0x00004088))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW2 掩码
#define		TRIG_ID_VALUE1								((UINT32)(0x0000408C))/*触发功能（第2组）
																											源ID和目的ID比较值
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		TRIG_HEADER_DW1_VALUE1						((UINT32)(0x00004090))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW1 比较值
#define		TRIG_HEADER_DW2_VALUE1						((UINT32)(0x00004094))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW2 比较值
//第三组
#define		TRIG_ID_MASK2								((UINT32)(0x00004098))/*触发功能（第3组）
																											源ID和目的ID掩码
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		TRIG_HEADER_DW1_MASK2						((UINT32)(0x0000409C))//过滤功能（第3组）HELLO FTYPE Packet Format Header DW1 掩码
#define		TRIG_HEADER_DW2_MASK2						((UINT32)(0x000040A0))//过滤功能（第3组）HELLO FTYPE Packet Format Header DW2 掩码
#define		TRIG_ID_VALUE2								((UINT32)(0x000040A4))/*触发功能（第3组）
																											源ID和目的ID比较值
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		TRIG_HEADER_DW1_VALUE2						((UINT32)(0x000040A8))//过滤功能（第3组）HELLO FTYPE Packet Format Header DW1 比较值
#define		TRIG_HEADER_DW2_VALUE2						((UINT32)(0x000040AC))//过滤功能（第3组）HELLO FTYPE Packet Format Header DW2 比较值
//第四组
#define		TRIG_ID_MASK3								((UINT32)(0x000040B0))/*触发功能（第2组）
																											源ID和目的ID掩码
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		TRIG_HEADER_DW1_MASK3						((UINT32)(0x000040B4))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW1 掩码
#define		TRIG_HEADER_DW2_MASK3						((UINT32)(0x000040B8))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW2 掩码
#define		TRIG_ID_VALUE3								((UINT32)(0x000040BC))/*触发功能（第2组）
																											源ID和目的ID比较值
																											Bit[31:16]: Src ID
																											Bit[15:0] : Dest ID*/
#define		TRIG_HEADER_DW1_VALUE3						((UINT32)(0x000040C0))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW1 比较值
#define		TRIG_HEADER_DW2_VALUE3						((UINT32)(0x000040C4))//过滤功能（第2组）HELLO FTYPE Packet Format Header DW2 比较值


/***********************************************分光监控寄存器**************************************************/
/*
Bit[13]：0：第4组触发条件无效 1：第4组触发条件有效
Bit[12]：0：第3组触发条件无效 1：第3组触发条件有效
Bit[11]：0：第2组触发条件无效 1：第2组触发条件有效
Bit[10]：0：第1组触发条件无效 1：第1组触发条件有效
Bit[9]：0：第4组过滤条件无效 1：第4组过滤条件有效
Bit[8]：0：第3组过滤条件无效 1：第3组过滤条件有效
Bit[7]：0：第2组过滤条件无效 1：第2组过滤条件有效
Bit[6]：0：第1组过滤条件无效 1：第1组过滤条件有效
Bit[5]: 数据包单次触发使能，0：不使能  1：使能（FPGA单次触发完成后写0）
Bit[4]: 数据包触发模式，    0：连续触发1：次数
Bit[3]: 数据包触发开关      0：不触发  1：触发
Bit[2]：数据包过滤模式      0：符合条件的上传 1：符合条件的过滤不上传（过滤开关为1）
Bit[1]：数据包过滤开关      0：不过滤全部上传 1：过滤
Bit[0]：数据包总监控使能    0：禁止监控 1：使能监控
*/
#define		SPEC_MON_PKT_ENABLE					((UINT32)(0x00005000))
#define		SPEC_MON_TRIG_DEEP					((UINT32)(0x00005004))

// n表示Condition编号，范围为0~4；x表示寄存器偏移，范围为0~5。
#define     SPECT_FILTER_COND_MASK(n,x)  ((UINT32)(0x00005008 + 28*(n) + 4*(x)))
#define     SPECT_FILTER_COND_VALUE(n,x) ((UINT32)(0x0000501C + 28*(n) + 4*(x)))

#define     SPECT_TRIG_COND_MASK(n,x)    ((UINT32)(0x000050A8 + 28*(n) + 4*(x)))
#define     SPECT_TRIG_COND_VALUE(n,x)   ((UINT32)(0x000050BC + 28*(n) + 4*(x)))

//第一组
#define		FILTER_PKT_DW1_MASK_0				((UINT32)(0x00005008))//过滤功能（第1组）数据包DW1掩码
#define		FILTER_PKT_DW2_MASK_0				((UINT32)(0x0000500C))//过滤功能（第1组）数据包DW2掩码
#define		FILTER_PKT_DW3_MASK_0				((UINT32)(0x00005010))//过滤功能（第1组）数据包DW3掩码
#define		FILTER_PKT_DW4_MASK_0				((UINT32)(0x00005014))//过滤功能（第1组）数据包DW4掩码
#define		FILTER_PKT_DW5_MASK_0				((UINT32)(0x00005018))//过滤功能（第1组）数据包DW5掩码

#define		FILTER_PKT_DW1_VALUE_0				((UINT32)(0x0000501C))//过滤功能（第1组）数据包DW1比较值
#define		FILTER_PKT_DW2_VALUE_0				((UINT32)(0x00005020))//过滤功能（第1组）数据包DW2比较值
#define		FILTER_PKT_DW3_VALUE_0				((UINT32)(0x00005024))//过滤功能（第1组）数据包DW3比较值
#define		FILTER_PKT_DW4_VALUE_0				((UINT32)(0x00005028))//过滤功能（第1组）数据包DW4比较值
#define		FILTER_PKT_DW5_VALUE_0				((UINT32)(0x0000502C))//过滤功能（第1组）数据包DW5比较值
//第二组
#define		FILTER_PKT_DW1_MASK_1				((UINT32)(0x00005030))//过滤功能（第2组）数据包DW1掩码
#define		FILTER_PKT_DW2_MASK_1				((UINT32)(0x00005034))//过滤功能（第2组）数据包DW2掩码
#define		FILTER_PKT_DW3_MASK_1				((UINT32)(0x00005038))//过滤功能（第2组）数据包DW3掩码
#define		FILTER_PKT_DW4_MASK_1				((UINT32)(0x0000503C))//过滤功能（第2组）数据包DW4掩码
#define		FILTER_PKT_DW5_MASK_1				((UINT32)(0x00005040))//过滤功能（第2组）数据包DW5掩码

#define		FILTER_PKT_DW1_VALUE_1				((UINT32)(0x00005044))//过滤功能（第2组）数据包DW1比较值
#define		FILTER_PKT_DW2_VALUE_1				((UINT32)(0x00005048))//过滤功能（第2组）数据包DW2比较值
#define		FILTER_PKT_DW3_VALUE_1				((UINT32)(0x0000504C))//过滤功能（第2组）数据包DW3比较值
#define		FILTER_PKT_DW4_VALUE_1				((UINT32)(0x00005050))//过滤功能（第2组）数据包DW4比较值
#define		FILTER_PKT_DW5_VALUE_1				((UINT32)(0x00005054))//过滤功能（第2组）数据包DW5比较值

//第三组
#define		FILTER_PKT_DW1_MASK_2				((UINT32)(0x00005058))//过滤功能（第3组）数据包DW1掩码
#define		FILTER_PKT_DW2_MASK_2				((UINT32)(0x0000505C))//过滤功能（第3组）数据包DW2掩码
#define		FILTER_PKT_DW3_MASK_2				((UINT32)(0x00005060))//过滤功能（第3组）数据包DW3掩码
#define		FILTER_PKT_DW4_MASK_2				((UINT32)(0x00005064))//过滤功能（第3组）数据包DW4掩码
#define		FILTER_PKT_DW5_MASK_2				((UINT32)(0x00005068))//过滤功能（第3组）数据包DW5掩码

#define		FILTER_PKT_DW1_VALUE_2				((UINT32)(0x0000506C))//过滤功能（第3组）数据包DW1比较值
#define		FILTER_PKT_DW2_VALUE_2				((UINT32)(0x00005070))//过滤功能（第3组）数据包DW2比较值
#define		FILTER_PKT_DW3_VALUE_2				((UINT32)(0x00005074))//过滤功能（第3组）数据包DW3比较值
#define		FILTER_PKT_DW4_VALUE_2				((UINT32)(0x00005078))//过滤功能（第3组）数据包DW4比较值
#define		FILTER_PKT_DW5_VALUE_2				((UINT32)(0x0000507C))//过滤功能（第3组）数据包DW5比较值

//第四组
#define		FILTER_PKT_DW1_MASK_3				((UINT32)(0x00005080))//过滤功能（第4组）数据包DW1掩码
#define		FILTER_PKT_DW2_MASK_3				((UINT32)(0x00005084))//过滤功能（第4组）数据包DW2掩码
#define		FILTER_PKT_DW3_MASK_3				((UINT32)(0x00005088))//过滤功能（第4组）数据包DW3掩码
#define		FILTER_PKT_DW4_MASK_3				((UINT32)(0x0000508C))//过滤功能（第4组）数据包DW4掩码
#define		FILTER_PKT_DW5_MASK_3				((UINT32)(0x00005090))//过滤功能（第4组）数据包DW5掩码

#define		FILTER_PKT_DW1_VALUE_3				((UINT32)(0x00005094))//过滤功能（第4组）数据包DW1比较值
#define		FILTER_PKT_DW2_VALUE_3				((UINT32)(0x00005098))//过滤功能（第4组）数据包DW2比较值
#define		FILTER_PKT_DW3_VALUE_3				((UINT32)(0x0000509C))//过滤功能（第4组）数据包DW3比较值
#define		FILTER_PKT_DW4_VALUE_3				((UINT32)(0x000050A0))//过滤功能（第4组）数据包DW4比较值
#define		FILTER_PKT_DW5_VALUE_3				((UINT32)(0x000050A4))//过滤功能（第4组）数据包DW5比较值
//触发功能
//第一组
#define		TRIG_PKT_DW1_MASK_0					((UINT32)(0x000050A8))//触发功能（第1组）数据包DW1掩码
#define		TRIG_PKT_DW2_MASK_0					((UINT32)(0x000050AC))//触发功能（第1组）数据包DW2掩码
#define		TRIG_PKT_DW3_MASK_0					((UINT32)(0x000050B0))//触发功能（第1组）数据包DW3掩码
#define		TRIG_PKT_DW4_MASK_0					((UINT32)(0x000050B4))//触发功能（第1组）数据包DW4掩码
#define		TRIG_PKT_DW5_MASK_0					((UINT32)(0x000050B8))//触发功能（第1组）数据包DW5掩码

#define		TRIG_PKT_DW1_VALUE_0				((UINT32)(0x000050BC))//触发功能（第1组）数据包DW1比较值
#define		TRIG_PKT_DW2_VALUE_0				((UINT32)(0x000050C0))//触发功能（第1组）数据包DW2比较值
#define		TRIG_PKT_DW3_VALUE_0				((UINT32)(0x000050C4))//触发功能（第1组）数据包DW3比较值
#define		TRIG_PKT_DW4_VALUE_0				((UINT32)(0x000050C8))//触发功能（第1组）数据包DW4比较值
#define		TRIG_PKT_DW5_VALUE_0				((UINT32)(0x000050CC))//触发功能（第1组）数据包DW5比较值

//第二组
#define		TRIG_PKT_DW1_MASK_1					((UINT32)(0x000050D0))//触发功能（第2组）数据包DW1掩码
#define		TRIG_PKT_DW2_MASK_1					((UINT32)(0x000050D4))//触发功能（第2组）数据包DW2掩码
#define		TRIG_PKT_DW3_MASK_1					((UINT32)(0x000050D8))//触发功能（第2组）数据包DW3掩码
#define		TRIG_PKT_DW4_MASK_1					((UINT32)(0x000050DC))//触发功能（第2组）数据包DW4掩码
#define		TRIG_PKT_DW5_MASK_1					((UINT32)(0x000050E0))//触发功能（第2组）数据包DW5掩码

#define		TRIG_PKT_DW1_VALUE_1				((UINT32)(0x000050E4))//触发功能（第2组）数据包DW1比较值
#define		TRIG_PKT_DW2_VALUE_1				((UINT32)(0x000050E8))//触发功能（第2组）数据包DW2比较值
#define		TRIG_PKT_DW3_VALUE_1				((UINT32)(0x000050EC))//触发功能（第2组）数据包DW3比较值
#define		TRIG_PKT_DW4_VALUE_1				((UINT32)(0x000050F0))//触发功能（第2组）数据包DW4比较值
#define		TRIG_PKT_DW5_VALUE_1				((UINT32)(0x000050F4))//触发功能（第2组）数据包DW5比较值

//第三组
#define		TRIG_PKT_DW1_MASK_2					((UINT32)(0x000050F8))//触发功能（第3组）数据包DW1掩码
#define		TRIG_PKT_DW2_MASK_2					((UINT32)(0x000050FC))//触发功能（第3组）数据包DW2掩码
#define		TRIG_PKT_DW3_MASK_2					((UINT32)(0x00005100))//触发功能（第3组）数据包DW3掩码
#define		TRIG_PKT_DW4_MASK_2					((UINT32)(0x00005104))//触发功能（第3组）数据包DW4掩码
#define		TRIG_PKT_DW5_MASK_2					((UINT32)(0x00005108))//触发功能（第3组）数据包DW5掩码

#define		TRIG_PKT_DW1_VALUE_2				((UINT32)(0x0000510C))//触发功能（第3组）数据包DW1比较值
#define		TRIG_PKT_DW2_VALUE_2				((UINT32)(0x00005110))//触发功能（第3组）数据包DW2比较值
#define		TRIG_PKT_DW3_VALUE_2				((UINT32)(0x00005114))//触发功能（第3组）数据包DW3比较值
#define		TRIG_PKT_DW4_VALUE_2				((UINT32)(0x00005118))//触发功能（第3组）数据包DW4比较值
#define		TRIG_PKT_DW5_VALUE_2				((UINT32)(0x0000511C))//触发功能（第3组）数据包DW5比较值

//第四组
#define		TRIG_PKT_DW1_MASK_3					((UINT32)(0x00005120))//触发功能（第4组）数据包DW1掩码
#define		TRIG_PKT_DW2_MASK_3					((UINT32)(0x00005124))//触发功能（第4组）数据包DW2掩码
#define		TRIG_PKT_DW3_MASK_3					((UINT32)(0x00005128))//触发功能（第4组）数据包DW3掩码
#define		TRIG_PKT_DW4_MASK_3					((UINT32)(0x0000512C))//触发功能（第4组）数据包DW4掩码
#define		TRIG_PKT_DW5_MASK_3					((UINT32)(0x00005130))//触发功能（第4组）数据包DW5掩码

#define		TRIG_PKT_DW1_VALUE_3				((UINT32)(0x00005134))//触发功能（第4组）数据包DW1比较值
#define		TRIG_PKT_DW2_VALUE_3				((UINT32)(0x00005138))//触发功能（第4组）数据包DW2比较值
#define		TRIG_PKT_DW3_VALUE_3				((UINT32)(0x0000513C))//触发功能（第4组）数据包DW3比较值
#define		TRIG_PKT_DW4_VALUE_3				((UINT32)(0x00005140))//触发功能（第4组）数据包DW4比较值
#define		TRIG_PKT_DW5_VALUE_3				((UINT32)(0x00005144))//触发功能（第4组）数据包DW5比较值


#define		CTRL_ADDR_MASK        ((0x1U<<10)-1)
#define		CTRL_WRITE(addr, val) ((0x1U<<31)|(((val) & 0xFFFF)<<12)|((addr) & CTRL_ADDR_MASK))
#define		CTRL_READ(addr)       ((0x0U<<31)|((0   & 0xFFFF)<<12)|((addr) & CTRL_ADDR_MASK))


// NREAD、Nwrite、Swrite 超时, 微秒为单位
#define     TIME_OUT_IN_US                  ((INT64)3000000)        // 3秒超时

#define		BIT_CLR(X,n) ((X)&(~(1<<(n))))
#define		BIT_SET(X,n) ((X)|(1<<(n)))
#define		BIT_GET(X,y) ((X) >> (y) & 1)

#define     DataType_NREAD			1
#define     DataType_DoorBell		2
#define     DataType_NWRITE			3
#define     DataType_NWRITE_R		4
#define     DataType_SWRITE			5
#define     DataType_Message		6
#define     DataType_DataStream		7
#define     DataType_Passthrough	8

#define     RX_COM_Len				32
#define     RX_COM_Len_Passthrough	28

#define     SHOLD_UPDTAE			0x40000
#define     TIMEOUT_MS				1


// 内核空间资源
typedef struct _KERNEL_MEMORY
{
	BOOL				valid;		// 空间可用
	UINT32				len;		// 空间长度
	UINT32				curOff;		// 当前访问偏移
	PUINT32				usrAddr;	// 用户起始地址
	ULARGE_INTEGER		phyAddr;	// 物理起始地址
	CRITICAL_SECTION    cs;         // 空间互斥访问
	LARGE_INTEGER		start_time;
	LARGE_INTEGER		freq;
	LARGE_INTEGER		end_time;
}KER_MEM, *PKER_MEM;

typedef struct _SRIO_TX_PKT
{
	UINT32      len : 10;     ///< 包含hd和data两个字段的字节长度,只能是8的整数倍
	UINT32      dir : 2;      ///< 0表示下行包为IREQ，1表示下行包为TRESP
	UINT32      tcnt : 20;
	UINT32      gap;
	UINT16      srcId;
	UINT16      dstId;
	UINT32      rsv;
	SRIO_HEADER hd;
	UINT8       data[256];
}
SRIO_TX_PKT, *PSRIO_TX_PKT;

typedef struct _SRIO_TX_INITIATOR_PKT
{
	UINT32      SOF_mesg;     ///0xAAAA5555
	UINT32      data_len : 16;
	UINT32      data_type : 4;
	UINT32      Prio : 2;
	UINT32      reserve0 : 10;
	UINT16      srcId;
	UINT16      dstId;
	UINT16      Nread_Len;
	UINT16      reserve1;
	UINT32      Num_Of_Data;
	UINT32      gap;
	UINT64      Addr : 34;
	UINT64      reserve2 : 30;
	SRIO_HEADER hd;
	//UINT8       data[16384];//16k
}
SRIO_TX_INITIATOR_PKT, *PSRIO_TX_INITIATOR_PKT;

typedef struct _SRIO_TX_TARGET_PKT
{
	UINT32      SOF_mesg;     ///0xAAAA5555
	UINT16      data_len;
	UINT16      reserve0;
	UINT16      srcId;
	UINT16      dstId;
	UINT32      reserve1;
	UINT64      reserve2;
	UINT64      reserve3;
	SRIO_HEADER hd;
	UINT8       data[16384];
}
SRIO_TX_TARGET_PKT, *PSRIO_TX_TARGET_PKT;


typedef struct _SRIO_RX_PKT
{
	UINT32      SOF_mesg;     ///0xAAAA5555
	UINT32      data_len : 16;
	UINT32		data_type : 4;
	UINT32      reserve0 : 12;
	UINT16      srcId;
	UINT16      dstId;
	SRIO_RX_TIMETAG   time;
	UINT64      Addr : 34;
	UINT64      SeqNo : 30;
	SRIO_HEADER hd;
	UINT8       data[16384];
}
SRIO_RX_PKT, *PSRIO_RX_PKT;

typedef union _DMA_PKT 
{
	SRIO_TX_PKT tx;
	SRIO_RX_PKT rx;
	UINT8       data[512];
}DMA_PKT, *PDMA_PKT;

// 设备状态
class SRIO {
public:
	SRIO();
	~SRIO();

	static SRIO * SrioHandle[SRIO_MAX_DEV][SRIO_MAX_CH];

	static const UINT64 SRIO_CONST_MAGIC = 0x5754434443A85647;
	static const size_t SRIO_RX_BUF_SIZE = 0x1000000; //16M
public:
	static UINT32 DeviceEnum(PSRIO_DEVINFO pDevInfo);
	static INT32 OpenChannel(UINT32 devNum, UINT32 chNum, HANDLE &hDev);
	static INT32 FirmwareUpdate(UINT32 instance, const wchar_t *fileName, volatile UINT32 *pProgress);
	static BOOL  HandleCheck(HANDLE hDev);
	static void SRIODMA_Init(SRIO *pSrioDev, UINT32 chNum);
	static VOID  CloseChannel(HANDLE hDev) { 
//#ifdef _PRINT_DMA_DATA_ 
#ifdef WIN32 
		std::ofstream temp("tx_initiatordma_space.bin", std::ios::out | std::ios::binary);
		if (temp.is_open()) {
			temp.write((const char *)((SRIO *)hDev)->initiator_dma.usrAddr, ((SRIO *)hDev)->initiator_dma.len);
			temp.close();
		}

		temp.open("tx_targetdma_space.bin", std::ios::out | std::ios::binary);
		if (temp.is_open()) {
			temp.write((const char *)((SRIO *)hDev)->target_dma.usrAddr, ((SRIO *)hDev)->target_dma.len);
			temp.close();
		}

		temp.open("rx_dma_space.bin", std::ios::out | std::ios::binary);
		if (temp.is_open()) {
			temp.write((const char *)((SRIO *)hDev)->rxdma.usrAddr, ((SRIO *)hDev)->rxdma.len);
			temp.close();
		}
#endif
		((SRIO *)hDev)->WriteReg(SOFT_REG_RST, 0xFFFFFFFF);
		((SRIO *)hDev)->RecvDataTimeTag.close();
		SRIO::SrioHandle[((SRIO *)hDev)->devInst][((SRIO *)hDev)->chInst] = nullptr;
		delete ((SRIO *)hDev); };


	void ResetChannel() 
	{
		WriteChannelReg(SRIO_SOFT_RESET, 0xFFFFFFFF);
		Sleep(100);
		if (this->cur_ch==0)
		{
			WriteReg(SRIO_RESET_IP0, 0xFFFFFFFF);
		}
		Sleep(10);
		if (this->cur_ch==1)
		{
			WriteReg(SRIO_RESET_IP1, 0xFFFFFFFF);
		}

	};
	void GetPortStatus(SRIO_PORT_INFO &info);
	void GetVersion(PSRIO_VERSION ver);
	void SetTimeMode(UINT32 tmode);
	UINT32 GetTimeMode() { return this->ReadReg(SRIO_TIME_MODE); };
	void SetLocalTimeToHardware();
	//////////////////////////////////////////////////////////////////////////////
	// SRIO包收发
public:
	UINT32 GetTxPacketCount() { return ReadChannelReg(SRIO_TX_CNT); };
	UINT32 GetRxPacketCount() { return ReadChannelReg(SRIO_RX_CNT); };
	INT32  Send_INITIATOR_Packet(PSRIO_TX_INITIATOR_PKT array, UINT32 numPkt, PUINT8 data,UINT32 data_len);
	//INT32  Send_INITIATOR_Packet(PSRIO_TX_INITIATOR_PKT array, UINT32 numPkt);
	UINT32  Send_TARGET_Packet(PSRIO_TX_TARGET_PKT array, UINT32 numPkt);
	enum { SRIO_DIR_IREQ = 0, SRIO_DIR_TRESP = 1 };

	//一组状态标志
	UINT32						Nr_Cur_Tid;
	UINT32						cur_ch;
	UINT32						Irq_Status = 0;
	//一组中断标志
	std::atomic<int>					irq_ch_reset = 0; //通道复位标识
	std::atomic<int>					irq_dma = 0;
	std::atomic<int>					irq_doorbell = 0;
	std::atomic<int>					irq_nread = 0;

	//////////////////////////////////////////////////////////////////////////////
	// 寄存器读写

	UINT32 ReadReg(UINT32 addr) {
		UINT32 value = 0;
		value = this->bar0[addr >> 2];
		if (value == 0xffffffff)
			value = this->bar0[addr >> 2];
		return value;
	};

	VOID   WriteReg(UINT32 addr, UINT32 value) {
		this->bar0[addr >> 2] = value;
	};

	UINT32 ReadChannelReg(UINT32 addr) {
		UINT32 value = 0;
		value = this->chReg[addr >> 2];
		if(value==0xffffffff)
			value = this->chReg[addr >> 2];
		return value;
	};

	VOID   WriteChannelReg(UINT32 addr, UINT32 value){this->chReg[addr >> 2] = value;};
	std::atomic<int>					payload_len = 0; //有效数据长度
	int BwTestEnable();

	int TXDelayTest();

	int RXDelayTest();
	//////////////////////////////////////////////////////////////////////////////
	// CDCM6208 时钟芯片配置
public:
	BOOL   CdcmClockSet(const char * filename);
	BOOL   CdcmClockSet(const UINT32 * regs);
	BOOL   CdcmClockSetInit(const UINT32 * regs);
	BOOL   Cdcm_rate = 0;
	UINT32 ReadCdcmReg(UINT32 addr) {
		UINT32 value = 0x80000000 | ((addr & 0x7FF) << 16);
		value = _byteswap_ulong(value);
		this->cdcm.CommonTransfer(sizeof(UINT32), (unsigned char *)&value);
		return _byteswap_ulong(value);
	};
	void   WriteCdcmReg(UINT32 addr, UINT32 value) {
		value = ((addr & 0x7FF) << 16) | (value & 0xFFFF);
		value = _byteswap_ulong(value);
		this->cdcm.CommonTransfer(sizeof(UINT32), (unsigned char *)&value);
		Sleep(10);
	};
	void   CdcmReset() {
		if (!this->cdcm.Init()) {
			return;
		}
		this->WriteReg(SRIO_CDCM_RST, 0x55AAAA55);
		MicroTimer::MicroDelay(10000);
	};
	void   CdcmUnreset() {
		this->WriteReg(SRIO_CDCM_RST, 0x11223344);
		MicroTimer::MicroDelay(10000);
	};

private:
	QSPI   cdcm;
	std::unique_ptr<SysMutex> mtxCdcm;      ///< Cdcm为板上唯一资源，访问需要互斥
	static const UINT32 cdcmDefault[2][21];    ///< 默认CDCM配置速率

	//////////////////////////////////////////////////////////////////////////////
	// 动态速率切换
public:
	INT32 SetRate(UINT32 rate);
	INT32 GetRate(UINT32 &rate);
private:
public:
	static const UINT32 drpRateValue[2][5][310]; ///< DRP 寄存器配置值

	UINT32 DrpRead(UINT32 ch, UINT32 addr)
	{

		UINT32 tempdata;
		if (ch == 0)
		{
			WriteReg(SRIO_DRP_CTRL0, CTRL_READ(addr));
			do {
				tempdata = ReadReg(SRIO_DRP_CTRL_DONE0);
			} while (!tempdata);
			return ReadReg(SRIO_DRP_CTRL_RDDATA0);
		}
		else if (ch == 1)
		{
			WriteReg(SRIO_DRP_CTRL1, CTRL_READ(addr));
			do {
				tempdata = ReadReg(SRIO_DRP_CTRL_DONE1);
			} while (!tempdata);
			return ReadReg(SRIO_DRP_CTRL_RDDATA1);
		}
	}

	VOID DrpWrite(UINT32 ch, UINT32 addr, UINT32 value)
	{
		UINT32 tempdata;
		if (ch == 0)
		{
			WriteReg(SRIO_DRP_CTRL0, CTRL_WRITE(addr, value));
			do {
				tempdata = ReadReg(SRIO_DRP_CTRL_DONE0);
			} while (!tempdata);
		}
		else if (ch == 1)
		{
			WriteReg(SRIO_DRP_CTRL1, CTRL_WRITE(addr, value));
			do {
				tempdata = ReadReg(SRIO_DRP_CTRL_DONE1);
			} while (!tempdata);
		}
	}

	VOID DrpReset(){
		//WriteChannelReg(SRIO_GTY_RST, (-1));
		Sleep(100);
	}

	UINT32 pkg_statistics(PUINT32 addr,UINT32 len)
	{
		UINT32 cnt = 0;
		PUINT32 buff_end = this->rxdma.usrAddr + (this->rxdma.len / 4);
		for (UINT32 i = 0; i < len/4; i++)
		{
			if (addr >= buff_end)
				addr = this->rxdma.usrAddr;
			if (*addr == 0xAAAA5555)
				cnt++;
			addr++;
		}
		return cnt;
	}

	void RxDataInterrupt(void);
	int NrInterrupt(int ch);
	int DbInterrupt(int ch);
private:
	//////////////////////////////////////////////////////////////////////////////
	// 数据上行处理
	CircularBuffer<unsigned char>		rxbuf;
	CircularBuffer<unsigned char>		bwtestbuf;
	/*add start 2025.12.22*/

	/*add end 2025.12.22*/
	std::thread                 rxData;
	std::thread                 rxMesg;
	std::thread                 update_dataAddr;
	unsigned long long                totalRecvCnt = 0;  // 所有上行包计数
	unsigned long long                totalRecvByteCnt = 0;  // 所有上行包字节计数
	unsigned long long                totalInLineByteCnt = 0;  // 所有上行包入队字节计数
	unsigned long long                totalOutLineByteCnt = 0;  // 所有上行包出队字节计数
#ifdef _DEBUG
	std::ofstream               agentDmaFile;
	std::ofstream               hostDmaFile;
#endif // _DEBUG

#ifdef _PRINT_DMA_DATA_
	std::ofstream               RXDmaFile;
	std::ofstream               TXDmaFile;
#endif // _PRINT_DMA_DATA
	std::ofstream               RecvDataFile;
	std::ofstream               RecvDataTimeTag;
	void RecvDataPro(PUINT32 DmaAddr, UINT32 len);
	void RxMesgThread(void);
	void Update_dataAddrThread(void);
	// 打印SRIO_RX_PKT包的时间戳
	void PrintTimestamp(SRIO_RX_TIMETAG &newpkt, SRIO_RX_TIMETAG &oldpkt);
	//////////////////////////////////////////////////////////////////////////////
	// HOST 处理
private:

	/// 响应标志，发送一个请求包 + 1，收到一个响应包-1
	/// 当tag 大于 64 时通信状态会置错误标志
	std::atomic<INT32>              msg_resp_tag = 0; ///< 消息响应计数标志
	std::atomic<INT32>              nod_resp_tag = 0; ///< 不带数据响应计数标志
	std::atomic<UINT32>             msg_resp_err = 0; ///< 当响应收到err包计数
	std::atomic<UINT32>             nod_resp_err = 0; ///< 当响应收到err包计数
	UINT32                          irespMsgCnt  = 0;
	UINT32                          irespNodCnt  = 0;
	UINT32                          irespDataCnt = 0;

	/// 带数据的响应包必须等待，不带数据的响应包可以根据以下标志切换是否等待
	bool                            wait_resp_flag = false; 

	//////////////////////////////////////////////////////////////////////////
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

		// Swrite没有tid，防止客户当流数据包使用，发送不能支持重入，需要加锁
		std::mutex                  mtxSwrite;

		//////////////////////////////////////////////////////////////////////////
		// 消息

		// 需要支持多个源ID和目标ID的模式

		// 只要信箱低2位和信件一致则需要排队
		std::mutex                  mtxMsg[4][4];   // 消息支持4个信箱 4个信件
		std::atomic<bool>           msgtag[256];    // 每个消息包的响应标识{letter(2b), mbox(2b), msgseg(4b)}
		std::atomic<bool>           msgerr[256];    // 响应标志是否为ERROR

		CircularBuffer<SRIO_DB_INFO> DB;

		

public:
	void   SetHostRespWaitFlag(bool val) { wait_resp_flag = val; };
	bool   GetHostRespWaitFlag() { return wait_resp_flag; };

#ifdef _NREAD_TIME_DEBUG_
	const static unsigned int NREAD_TIME_TAG_CNT = 0x1000;
	// Nread 延迟调试
	UINT64 tset[10][NREAD_TIME_TAG_CNT];
	UINT32 tcnt[10] = { 0,0,0,0,0,0,0,0,0,0 };
#endif // _NREAD_TIME_DEBUG_

	//////////////////////////////////////////////////////////////////////////////
	// 门铃
	INT32 DoorbellSend(UINT16 srcid, UINT16 dstid, UINT16 info, UINT32 ctrl, UINT32 gap = 0, UINT32 repeat =1, UINT32 usWait = 3000000);

	//////////////////////////////////////////////////////////////////////////////
	// Nwrite NRead Swrite Nwrite_R
	INT32 Nread(UINT16 srcid, UINT16 dstid, UINT64 destAddr, PVOID buf, UINT32 size, UINT32 ctrl, UINT32 gap = 0, UINT32 repeat = 1, UINT32 usWait = 300000000);
	INT32 Nwrite(UINT16 srcid, UINT16 dstid, UINT64 destAddr, PVOID buf, UINT32 size, UINT32 ctrl, UINT32 gap = 0, UINT32 repeat = 1, UINT32 usWait = 3000000);
	INT32 Swrite(UINT16 srcid, UINT16 dstid, UINT64 destAddr, PVOID buf, UINT32 size, UINT32 ctrl, UINT32 gap = 0, UINT32 repeat = 1, UINT32 usWait = 3000000);

	//////////////////////////////////////////////////////////////////////////////
	// Message
	INT32 Message(UINT16 srcid, UINT16 dstid, SRIO_MSG_INFO	&msgCfg, PVOID buf, UINT32 size, UINT32 gap = 0, UINT32 repeat = 1, UINT32 usWait = 3000000);

	/*
	   消息最大支持拆分为16个数据包；
	   除了最后一包长度可变，其余包要求长度相同；
	   单包只支持8、16、32、64、128、256几种长度；
	   MsgSizeParser 函数输入一个大小，判断长度是否能满足消息长度要求。
	*/
	bool MsgSizeParser(UINT32 size, UINT32 &count, UINT32 &sszie, UINT32 &lsize);
	//////////////////////////////////////////////////////////////////////////////
	// Datastream
	INT32 Datastream(UINT16 srcid, UINT16 dstid, SRIO_DS_INFO &cfg, PVOID pBuffer,  UINT32 size, UINT32 gap = 0, UINT32 repeat = 1 );


	//////////////////////////////////////////////////////////////////////////////
	// Maintain
	void  MaintReset();
	INT32 LocalRead(UINT32 offset, PUINT32 pData);
	INT32 LocalWrite(UINT32 offset, UINT32 data);
	INT32 MaintRead(UINT16 destID,UINT8 hopCnt, UINT32 offset,PUINT32 pData);
	INT32 MaintWrite(UINT16 destID, UINT8 hopCnt, UINT32 offset, UINT32 data);

private:
	//////////////////////////////////////////////////////////////////////////////
	// Agent 处理

	static const UINT32 MSG_PACK_RSC = 256; 

	static const size_t SRIO_AG_DB_SIZE = 0x1000000;
	static const size_t SRIO_AG_IO_SIZE = 0x1000000;
	static const size_t SRIO_AG_MG_SIZE = 0x1000000;
	static const size_t SRIO_AG_DS_SIZE = 0x1000000;

	bool                        commFlag = false;  ///< 通信开关，关闭后通信收不到消息
	bool                        softresp = false;  ///< 是否为软件应答模式(硬件应答开关)

	UltraMem                    agentMem;

	// 消息组包资源
	// 256个消息组包资源，编号0~255
	// 组包唯一信息key由{dstid,srcid,mbox,letter}组成
	bool                        msgRcUse[256];      // 组包资源是否在使用
	UINT64                      msgRcTimer[256];    // 通过记录超时时间戳进行超时判断
	UINT16                      segBitMask[256];    // 来一个包将对应位置1，当值为(1<<(msglen+1))-1时收齐
	SRIO_RX_PKT                 msgpkt[256][16];    // 允许乱序，收齐了再组包
	UINT64                      index2Key[256];     // 从index脚标定位组包唯一信息。
	std::map<UINT64, UINT8>     mKey2Index;         // 根据dstid,srcid,mbox,letter查找组包所在位置。
	UINT8                       iterRc;             // 遍历资源
	UINT8 MsgPackResourceRequest();
	void MsgPackResourceRelease(UINT64 key);

	// 数据流组包资源
	bool                        dsRcUse[256];         // 组包资源是否在使用
	UINT64                      dsRcTimer[256];       // 通过记录超时时间戳进行超时判断
	UINT64                      dsIndex2Key[256];     // 从index脚标定位组包唯一信息。
	std::map<UINT64, UINT8>     dsKey2Index;          // 根据dstid,srcid,mbox,letter查找组包所在位置。
	SRIO_DS_INFO                dsInfo[256];          // 包信息
	UINT32                      dsOffset[256];        // 当前包偏移
	UINT8                       dsData[256][0x10000]; // 数据缓存
	UINT8                       dsIterRc;             // 遍历资源
	UINT8 DsPackResourceRequest();
	void  DsPackResourceRelease(UINT64 key);
	


	// 各个线程负责响应包发送->数据PUSH->用户回调
	std::thread                 dbThread;
	std::thread                 ioThread;
	std::thread                 mgThread;
	std::thread                 dsThread;
	std::thread                 monThread;
	void AgentDbThread(void); 
	void AgentIoThread(void);
	void AgentMgThread(void);
	void AgentDsThread(void);
	void AgentNrThread(void);
	void AgentNwThread(void);
	void AgentNwRThread(void);
	void MonitorThread(void);
	//UINT64 ts_dbg[256][4]; // 时间调试变量 每个tid保存4个时间戳

	CircularBuffer<unsigned char> db;
	CircularBuffer<unsigned char> io;
	CircularBuffer<unsigned char> nw;
	CircularBuffer<unsigned char> nwr;
	CircularBuffer<unsigned char> nr;
	CircularBuffer<unsigned char> sw;
	CircularBuffer<unsigned char> mg;
	CircularBuffer<unsigned char> ds;
	CircularBuffer<unsigned char> resp;

	SRIO_CALLBACK               dbCall;
	SRIO_CALLBACK               ioCall;
	SRIO_CALLBACK               mgCall;
	SRIO_CALLBACK               dsCall;
	SRIO_MonCALLBACK               monCall;

	UINT32                      treqDbRecvCnt = 0;
	UINT32                      treqNrRecvCnt = 0;
	UINT32                      treqNWRecvCnt = 0;
	UINT32                      treqNWRespRecvCnt = 0;
	UINT32                      treqSWRecvCnt = 0;
	UINT32                      treqMgRecvCnt = 0;
	UINT32                      treqDsRecvCnt = 0;
	UINT32                      treqMonTxCnt = 0;
	UINT32                      treqMonRxCnt = 0;
	UINT32                      treqSpectRecvCnt = 0;

	UINT32                      treqDbDropCnt = 0;
	UINT32                      treqNrDropCnt = 0;
	UINT32                      treqNWDropCnt = 0;
	UINT32                      treqNWRespDropCnt = 0;
	UINT32                      treqSWDropCnt = 0;
	UINT32                      treqMgDropCnt = 0;
	UINT32                      treqDsDropCnt = 0;
	UINT32                      treqMonTxDropCnt = 0;
	UINT32                      treqMonRxDropCnt = 0;
	UINT32                      treqSpectDropCnt = 0;

	UINT32                      treqDbSendCnt = 0;
	UINT32                      treqNRSendCnt = 0;
	UINT32                      treqNWSendCnt = 0;
	UINT32                      treqNWRSendCnt = 0;
	UINT32                      treqSWSendCnt = 0;
	UINT32                      treqMgSendCnt = 0;
	UINT32                      treqDsSendCnt = 0;

	UINT32                      unknownDropCnt = 0;
	UINT32						SwSendPktCnt = 0;
	UINT64						NRSrioAddr = 0;
	UINT32						TimeLow_before_NRIRQ = 0;
	UINT32						TimeHigh_before_NRIRQ = 0;
	UINT32						TimeLow_after_NRIRQ = 0;
	UINT32						TimeHigh_after_NRIRQ = 0;
	SRIO_MSG_INFO				mg_info;
public:
	INT32 MmapRmt2LocRead(UINT16 id, UINT64 addr, PVOID buf, UINT32 size);
	INT32 MmapRmt2LocWrite(UINT16 id, UINT64 addr, PVOID buf, UINT32 size);

	void  dbSetCallback(SRIO_CALLBACK dbCallback) { dbCall = dbCallback; };
	void  ioSetCallback(SRIO_CALLBACK ioCallback) { ioCall = ioCallback; };
	void  mgSetCallback(SRIO_CALLBACK mgCallback) { mgCall = mgCallback; };
	void  dsSetCallback(SRIO_CALLBACK dsCallback) { dsCall = dsCallback; };
	void  monSetCallback(SRIO_MonCALLBACK monCallback) { monCall = monCallback; };
	void CommStart() { commFlag = true; softresp = false; }; ///< 打开通信标志，打开硬件应答
	void CommStop() { commFlag = false; softresp = true; };  ///< 关闭通信标志，关闭硬件应答

	void SoftRespSet(bool bval) { WriteChannelReg(SRIO_SOFT_RESP_EN, bval); softresp = bval; };
	bool SoftRespGet() { return softresp; };

	void GetWorkStatus(SRIO_WORK_STATUS &status);
	//////////////////////////////////////////////////////////////////////////////
	// 监控功能
	bool                        monflag;       ///< start or stop
	bool                      monTXDirection = false;       ///监控方向，发送端/接收端
	bool                      monRXDirection = false;       ///监控方向，发送端/接收端
private:
	static const size_t SRIO_MON_RING_SIZE = 0x1000000;

	CircularBuffer<unsigned char> mont;
	CircularBuffer<unsigned char> monr;

	UINT32                      seqnumTX;        ///< 监控Sequence Number
	UINT32                      seqnumRX;        ///< 监控Sequence Number
	UINT32                      monType;       ///< 0:正常监控 1:过滤 2:单次触发 3:多次触发
	// 触发与过滤条件
	bool                        monLogicNot = true;
	SRIO_MON_CONDITION          monCond[4];    ///< 4组条件或关系
	bool                        monCondEn[4];  ///< 条件启用

	// 监控统计信息
	UINT32                      MonRecvCnt;    ///< Trace监控收到包数量
	UINT32                      MonDropCnt;    ///< Trace监控丢弃包数量
	std::atomic<UINT64>         ireqByteCnt;   ///< >>> ireq包括SRIO帧头的字节计数
	std::atomic<UINT64>         irespByteCnt;  ///< <<< iresp包括SRIO帧头的字节计数
	std::atomic<UINT64>         treqByteCnt;   ///< <<< treq包括SRIO帧头的字节计数
	std::atomic<UINT64>         trespByteCnt;  ///< >>> tresp包括SRIO帧头的字节计数

	// 统计每个端口收发带宽和收发数量
	SRIO_STATS                  traceRecvStat;
	SRIO_STATS                  traceSendStat;
	SRIO_STATS                  tracePortRecvStat[0x10000];
	SRIO_STATS                  tracePortSendStat[0x10000];

	static const size_t                MON_TRIG_WAIT  = 0;
	static const size_t                MON_TRIG_COUNT = 1;
	static const size_t                MON_TRIG_READ  = 2;
	static const size_t                MON_TRIG_STOP  = 3;
	std::atomic <UINT32>               monTrigStatus = MON_TRIG_STOP;  // 触发状态机器 0:等待 1:计数 2:结束

	UINT32                             monTrigDeep = 0x1000;    // 触发深度
	UINT32                             monTrigOffset = 0x800;  // 触发偏移
	UINT32                             monTrigCounter = 0;  // 触发偏移

	bool MonConditionCheck(PSRIO_RX_PKT pkt);

public:

	INT32 MonStart(UINT32 direction);
	void  MonStop(UINT32 direction);
	INT32 GetRecvStat(UINT32 id, PSRIO_STATS pStat);
	INT32 GetSendStat(UINT32 id, PSRIO_STATS pStat);

	void MonConditionSet(UINT32 idx, SRIO_MON_CONDITION &cond,UINT32 direction, UINT32 type);
	void MonConditionClear(UINT32 idx, UINT32 direction);
	void MonConditionLogic(bool eq, UINT32 direction);
	void MonSetMode(UINT32 mode,UINT32	direction);
	INT32 MonSetTrig(UINT32 deep, UINT32  offset, UINT32 direction);


	//////////////////////////////////////////////////////////////////////////////
	// 分光监控
private:
	static const UINT32 SPECT_MON_EN = 0x100;
	static const size_t SRIO_AG_SPECT_SIZE = 0x1000000;
	CircularBuffer<unsigned char> spect;
	bool                        spectflag;       ///< start or stop
	UINT32						spectCnt = 0;
	SRIO_STATS                  spectRecvStat;
	SRIO_STATS                  spectPortStat[0x10000];
	std::thread                 specThread; 
public:
	INT32 SpectReadBlock(PSRIO_SPECT_PKT pPktBuf, PUINT32 pPktNum);
	void  SpectStart(UINT32 type);
	void  SpectStop();

	INT32 SpectModeSet(UINT32 mode);    // 过滤模式、单次触发、连续触发
	INT32 SpectFilterLogic(bool noteq); // noteq为TRUE时，不满足条件上传
	INT32 SpectTrigDeep(UINT32 deep);

	INT32 SpectFilterConditionSet(UINT32 idx, SRIO_SPECT_CONDITION cond);
	INT32 SpectFilterConditionClear(UINT32 idx);

	INT32 SpectTrigConditionSet(UINT32 idx, SRIO_SPECT_CONDITION cond);
	INT32 SpectTrigConditionClear(UINT32 idx);

	INT32 SpectGetStat(UINT32 id, PSRIO_STATS pStat);

	UINT32 SRIO_SetSoftEn(UINT32 Option, UINT32 En);
	UINT32 SRIO_SetRspEn(UINT32 En);
	UINT32 SRIO_SetRxEn(UINT32 En);
	UINT32 RxData_Proc();
	UINT32 SRIO_TIME_MODE_Set(UINT32 mode);
	UINT32 Save_file(volatile unsigned int *bufferold, volatile unsigned int *buffernew);
	double Get_Work_VCC();
	double Get_Work_Temp();
	//////////////////////////////////////////////////////////////////////////////
	// 基础信息
private:
	UINT64                    magic;
	bool                      threadFlag; ///< 线程工作标识
	UINT32                    devInst;    ///< 当前板卡的实例号（0-7）
	UINT32                    chInst;     ///< 当前控制的是第几通道（0~1）
	UINT32                    uiDevice;   ///< 驱动中设备句柄号
	UINT32                    chCnt;	  ///< 当前设备可用通道数

	std::unique_ptr<SysMutex> mtxSys;     ///< 系统级互斥防止重复打开

	PCI_CONFIG_HEADER_0       pciCfg;
	volatile UINT32 *	      bar0;	      ///< Bar0空间首地址
	volatile UINT32 *	      chReg;	  ///< 通道寄存器空间起始地址				      
	KER_MEM                   rxdma;
	KER_MEM						initiator_dma;
	KER_MEM						target_dma;
	UINT32						initiator_dma_update = 0;
	UINT32						target_dma_update;
	UINT32                    txFullCnt = 0;
	UINT32                    txEmptyCnt = 0;
	bool					rever_copy = 0;
	bool					rever_saddr_offset = 0;
	bool					rever_dma_data_addr = 0;
public:					      
	QSPI                      flash;
	SYSMON                    xadc;
	QSPI                      eeprom;
	XIIC                      qsfp[2];
	std::atomic<UINT64>		  passthrough = 0;
	UINT8 RomRead(UINT16 addr);
	UINT8 RomWriteEnable();
	UINT8 RomWrite(UINT16 addr, UINT8 val);
	UINT32 RxEn;
	UINT32 RspEn;

	CRITICAL_SECTION lock;

};

// HEX 数字转BCD码
#define HEX2BCD(X) (((X)%10) + ((((X)/10)%10)<<4))

#endif