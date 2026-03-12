// RapidIO_API.h : RapidIO_API DLL 的主头文件
//

#pragma once
#ifndef ___RAPIDIO_API_HEAD___
#define ___RAPIDIO_API_HEAD___


#ifdef __cplusplus
extern "C" {
#endif

	
#ifndef BOOL
typedef   int		BOOL;
#endif

#ifndef HANDLE
typedef void *		HANDLE;
#endif
/*
	数据类型定义
*/
	
typedef char			 SRIO_CHAR;
typedef unsigned char	 SRIO_UCHAR;
typedef unsigned short	 SRIO_UINT16;
typedef short			 SRIO_INT16;
typedef unsigned int	 SRIO_UINT32; 
typedef int				 SRIO_INT32;
typedef unsigned __int64 SRIO_UINT64;
typedef __int64			 SRIO_INT64;

typedef void*			SRIO_HANDLE;
typedef unsigned int	SRIO_BOOL;
typedef int				SRIO_RESULT;

#define SRIO_TRUE	1
#define SRIO_FALSE	0


/*--------------------------------------------错误码定义 开始--------------------------------------------*/
#define RES_SUCCESS					0
#define RES_ERR_NEW_MEM_FAIL		1
#define RES_ERR_DEL_MEM_FAIL		2
#define RES_ERR_DEV_OPER_FAIL		3
#define RES_ERR_INVALID_DEV_INFO	4
#define RES_ERR_INVALID_HANDLE		5
#define RES_ERR_DEV_IOCTRL_FAIL		6
#define RES_ERR_ITERATIVE_OPEN		7
#define RES_ERR_INVALID_PARAM		8
#define RES_ERR_NO_DEV_IN_SYS		9
#define RES_ERR_INVALID_PKT_LEN		10

#define RES_ERR_LIB32_USE_DEV64		11
#define RES_ERR_START_WORK_THREAD	12
#define RES_ERR_DOWN_DMA_BUF_FULL	16
#define RES_ERR_UNSUPPORT_CHL		17
#define RES_ERR_UNSUPPORT_PACK_LEN	18
#define RES_ERR_DEV_STILL_USING		19

#define RES_ERR_UPDMA_CHL_RESOURCE_INVALID	20	//上行DMA通道硬件资源信息无效
#define RES_ERR_DOWN_DMA_RESOURCE_INVALID	21	//下行DMA硬件资源信息无效
#define RES_ERR_INVALID_EVENT_INDEX			23	//设备事件通知的序号无效
#define RES_ERR_SYS_RESOURCE_NOT_ENOUGH		24	//系统资源不足，创建信号量、打开文件等系统相关操作失败

#define RES_ERR_OPEN_UP_CHL_FAILED	26
#define RES_ERR_COMMU_HW_TMOUT		31			//与硬件交互超时
#define RES_ERR_BUFFER_TOO_SMALL	34
#define RES_ERR_UNSUPPORT_FUNC		35			//不支持的功能
#define RES_ERR_DEVCHS_OPVERSTEP	36			//本地设备超出软件设备buff大小
#define RES_ERR_DEVCHS_HAS_OPEN		37			//设备通道已被打开
#define RES_ERR_NO_FIND_DEVCH		38
#define RES_ERR_DATA_LENG_OUT_SETTING		55		//下发的数据超出了设定长度
#define RES_ERR_HW_RESOURCE_NOT_ENOUGH		57		//硬件资源不足
#define RES_WARNING_RECV_BUF_TOO_SMALL		59		//接收数据的buf太小

#define RES_ERR_TIME_OUT			71
#define RES_ERR_CHANNEL_DIS         72

//--------------------------------------------错误码定义 结束----------------------------------------------//

//通道类型解析关键字定义
#define SIM_CH_FLAG			"_SIM_CH"			//仿真通道
#define BM_CH_FLAG			"_SRIO_BM"			//SRIO监控通道
#define GT_BM_FLAG			"_GT_BM"			//GT监控
#define INJECT_FLAG			"_INJECT"			//故障输入
#define GT_INJECT_FLAG		"_GT_INJECT"		//GT监控+故障注入



/*
	维护报文操作返回状态定义
*/
#define MAINTIAN_OPER_OKAY				(0x00)	
#define MAINTIAN_OPER_EXOKAY			(0x01)	
#define MAINTIAN_OPER_SLVERR			(0x02)	
#define MAINTIAN_OPER_DECERR			(0x03)

/*
	TID使用模式定义
		手动模式，报文TID由用户指定
		自动模式，报文TID由底层API自动申请、管理
*/
#define TID_USE_MANUAL_MODE		(0)		 //手动模式
#define TID_USE_AUTO_MODE		(1)		//自动模式


/*
	报文事务类型定义
*/
#define NREAD_PKT_TYPE			(0x24)
#define NWRITE_PKT_TYPE			(0x54)
#define NWRITE_R_PKT_TYPE		(0x55)
#define SWRITE_PKT_TYPE			(0x60)
#define DOOR_BELL_PKT_TYPE		(0xa0)
#define MESSAGE_PKT_TYPE		(0xb0)
#define RESP_ND_PKT_TYPE		(0xd0)
#define RESP_WD_PKT_TYPE		(0xd8)
#define MESSAGE_RESP_PKT_TYPE	(0xd1)
#define ATOMIC_INC_PKT_TYPE		(0x2c)
#define ATOMIC_DEC_PKT_TYPE		(0x2d)
#define ATOMIC_SET_PKT_TYPE		(0x2e)
#define ATOMIC_CLR_PKT_TYPE		(0x2f)
#define ATOMIC_TEST_PKT_TYPE	(0x5d)
#define CFG_READ_REQ_PKT_TYPE	(0x80)
#define CFG_WRITE_REQ_PKT_TYPE	(0x81)
#define CFG_READ_RESP_PKT_TYPE	(0x82)
#define CFG_WRITE_RESP_PKT_TYPE	(0x83)
#define CFG_PORT_WRITE_REQ_PKT_TYPE	(0x84)
#define FLOW_CTRL_PKT_TYPE				(0x70)

#define CONTROL_SYMBOL_TYPE				(0xee)

//定义板卡类型
#define BOARD_SCHEDULE_TYPE		(0x0)	//仿真
#define BOARD_MIX_TYPE			(0x1)	//仿真 + SRIO监控
#define BOARD_GT_MONTIOR_TYPE	(0x2)	//GT监控
#define BOARD_SRIO_MONTIOR_TYPE	(0x3)	//SRIO监控

#define BOARD_INJECT_TYPE		(0x4)	//故障注入
#define BOARD_GT_INJECT_TYPE		(0x5)	//故障注入+GT监控

//定义通道类型

#define SRIO_SIM_TYPE_CH		(0x0)	//仿真类型通道
#define SRIO_MONITOR_TYPE_CH	(0x1)	//SRIO类型监控通道
#define GT_MONITOR_TYPE_CH		(0x2)	//GT类型监控通道
#define GT_INJECT_TYPE				(0x5)

#define INJECT_TYPE					(0x4)

//最大支持的通道数
#define MAX_SRIO_CH_COUNT		(8)				//SRIO板卡最大支持的通道个数
#define INVALIDE_CAPACITY		(0xffffffff)	//能力寄存器无效值


//GTX监控下，设备ID位宽
#define GTX_DEV_ID_8BIT			8			//8Bit位宽
#define GTX_DEV_ID_16BIT		16			//16Bit位宽

//GTX监控下，扩展地址位宽
#define GTX_NO_EX_ADDR			0			//不使用扩展地址
#define GTX_EX_ADDR_16BIT		2			//16位扩展地址
#define GTX_EX_ADDR_32BIT		4			//32位扩展地址

//通道速率定义
#define CH_SPEED_1_25_GBPS		(0x1)		//1.25Gbps
#define CH_SPEED_2_5_GBPS		(0x2)		//2.5Gbps
#define CH_SPEED_3_125_GBPS		(0x3)		//3.125Gbps
#define CH_SPEED_5_GBPS			(0x5)		//5Gbps
#define CH_SPEED_6_25_GBPS		(0x6)		//6.25Gbps

//监控报文类型
#define SRIO_BM_HF_TYPE			(1)			//基于IPCore监控到的HELLOFORMAT报文
#define GTX_BM_HF_TYPE			(2)			//基于GTX监控到的HELLOFORMAT报文
#define GTX_BM_SC_TYPE			(3)			//基于GTX监控到的控制符报文

#pragma pack (4)

/*
	监控设备能力信息

*/

typedef struct _SRIO_MONITOR_CAPACITY_INFO_
{
	SRIO_UCHAR nMonitorType;		//监控类型:SRIO 或者 分光监控
	SRIO_UCHAR nChCount;			//通道个数
	SRIO_UCHAR nChSpeed;			//通道速率 

}SRIO_Monitor_Capacity_Info_st, *pSRIO_Monitor_Capacity_Info_st;

//SRIO通道能力寄存器
typedef struct _SRIO_CH_CAPACITY_
{
	BOOL		  bValidate;		//通道是否有效

	unsigned char nChLaneCount;		//lane数目
	unsigned char nSIMDmaCh;		//仿真通道
	unsigned char nBMDMACh;			//DMA通道
	unsigned char nChCap;			//通道能力：仿真、监控、仿真+监控
}SRIO_Ch_Capacity_st, *pSRIO_Ch_Capacity_st;


//SRIO板卡能力信息
typedef struct _SRIO_BOARD_CAPACIIY_
{
	unsigned char nBoardType;	//板卡类型：仿真卡、监控卡、仿真+监控
	unsigned char nChNum;		//板卡通道个数
	unsigned char nBankNum;		//板卡bank个数，对于8lane设备有效
	unsigned char nIDWidth;		//设备ID位宽
	unsigned char nBMDmaCh;		//监控使用的DMA通道
	unsigned char nChSpeed;		//通道速率0001-1.25Gbps  0011-2.5Gbps 0100-3.125Gbps 0110-5Gbps 
	SRIO_Ch_Capacity_st stChCap[MAX_SRIO_CH_COUNT];	//各通道能力

}SRIO_Board_Capacity_st, *pSRIO_Board_Capacity_st;


/*
	监控报文上报信息结构体
*/
typedef struct __RAPIDIO_iM_FRAME_INFO_
{
	SRIO_UINT32 tmHigh;		//报文时标高32位
	SRIO_UINT32 tmLow;		//报文时标低32位
	SRIO_UINT16 capLen;		//实际接收的数据帧的长度（单位：字节）
	SRIO_UINT16 frameLen;	//数据帧的长度，单位：字节

	SRIO_UCHAR portNum;		//通道号
	SRIO_UCHAR ackID;		//仅使基于GTX下采集时有效

	SRIO_UCHAR pktType;		//报文类型			//SRIO_BM_HF_TYPE、GTX_BM_HF_TYPE、GTX_BM_SC_TYPE
	SRIO_UCHAR tt;	//保留

	SRIO_UINT16 nCRC1;		//GTX监控时有效，记录CRC
	SRIO_UINT16 nCRC2;		//GTX监控时有效，记录CRC

	SRIO_UINT16 nSrcID;		//源ID
	SRIO_UINT16 nDestID;	//目的ID
} SRIO_iM_PktInfo_st, *pRapidIO_iM_PktInfo_st;


/*
	设备节点定义
*/
typedef struct __DEVICE_LIST_NODE_
{
	char *pName;
	struct __DEVICE_LIST_NODE_* pNexDev;
} DevNode_st, *pDevNode_st;

#pragma pack ()

/*
	*Rapidio HELLO format
*/
typedef union packet_type
{
	unsigned char nPktType;
	struct
	{
		unsigned char nTType : 4;
		unsigned char nFType : 4;

	}unType;

}PACKET_TYPE, *PPACKET_TYPE;

/*
	基本hello format类型格式，仅用于识别包类型
*/
typedef struct srio_hello_format
{
	unsigned char	nResver;
	PACKET_TYPE		unPktType;
	unsigned char	nResver1[6];
}SRIO_HELLO_FORMAT, *PSRIO_HELLO_FORMAT;


/*
	NREAD 报文格式定义
*/
typedef struct srio_hello_nread_pkt
{
	unsigned char	nSrcTID;
	unsigned char	nTTYPE : 4;
	unsigned char	nFTYPE : 4;

	unsigned char	nSizeMSB : 4;
	unsigned char	nCRF : 1;
	unsigned char	nPrio : 2;
	unsigned char	nRes1 : 1;

	unsigned char   nAddrMSB : 2;	//34位地址高两位
	unsigned char   nRes2 : 2;
	unsigned char   nSizeLSB : 4;	//Size 低4位

	unsigned int	nAddrLSB;	//34位地址低32位

}SRIO_HELLO_NREAD_PKT, *PSRIO_HELLO_NREAD_PKT;


/*
	NWRITE 报文格式定义
*/
typedef struct srio_hello_nwrite_pkt
{
	unsigned char	nSrcTID;
	unsigned char	nTTYPE : 4;
	unsigned char	nFTYPE : 4;

	unsigned char	nSizeMSB : 4;
	unsigned char	nCRF : 1;
	unsigned char	nPrio : 2;
	unsigned char	nRes1 : 1;

	unsigned char   nAddrMSB : 2;	//34位地址高两位
	unsigned char   nRes2 : 2;
	unsigned char   nSizeLSB : 4;	//Size 低4位

	unsigned int	nAddrLSB;	//34位地址低32位
}SRIO_HELLO_NWRITE_PKT, SRIO_HELLO_NWRITE_R_PKT, *PSRIO_HELLO_NWRITE_PKT,*PSRIO_HELLO_NWRITE_R_PKT;


/*
	SWRITE 报文格式定义
*/
typedef struct srio_hello_swrite_pkt
{
	unsigned char	nRes1;
	unsigned char	Res2 : 4;
	unsigned char	nFTYPE : 4;

	unsigned char	nSizeMSB : 4;
	unsigned char	nCRF : 1;
	unsigned char	nPrio : 2;
	unsigned char	nRes2 : 1;

	unsigned char   nAddrMSB : 2;	//34位地址高两位
	unsigned char   nRes4 : 2;
	unsigned char   nSizeMSL : 4;	//Size 低4位

	unsigned int	nAddrLSB;	//34位地址低32位
}SRIO_HELLO_SWRITE_PKT, *PSRIO_HELLO_SWRITE_PKT;


/*
	DOORBELL 报文格式定义
*/

typedef struct srio_hello_db_pkt
{
	unsigned char	nSrcTID;
	unsigned char	nRes1 : 4;
	unsigned char	nFTYPE : 4;

	unsigned char	nRes2 : 4;
	unsigned char	nCRF : 1;
	unsigned char	nPrio : 2;
	unsigned char	nRes3 : 1;


	unsigned char   nRes4;
	unsigned char   nInfoMSB;
	unsigned char   nInfoLSB;

	unsigned short	nRes5;

}SRIO_HELLO_DB_PKT, *PSRIO_HELLO_DB_PKT;

/*
	MSG 报文格式定义
*/

typedef struct srio_hello_msg_pkt
{
	unsigned char	nMsgSeq : 4;
	unsigned char	nMsgLen : 4;

	unsigned char	nRes1 : 4;
	unsigned char	nFTYPE : 4;

	unsigned char	nSizeMSB : 4;
	unsigned char	nCRF : 1;
	unsigned char	nPrio : 2;
	unsigned char	nRes2 : 1;

	unsigned char	nRes3 : 4;
	unsigned char	nSizeLSB : 4;

	unsigned short	nRes4;


	unsigned char  nMailBoxMSB : 2;
	unsigned char	nRes6 : 6;

	unsigned char	nLtr : 2;
	unsigned char	nRes5 : 2;
	unsigned char	nMailBoxLSB : 4;
	

}SRIO_HELLO_MSG_PTK, *PSRIO_HELLO_MSG_PKT;

//单包消息应答信息
typedef struct srio_signel_msg_resp_info
{
	unsigned char nMBox : 6;
	unsigned char nLetter : 2;
}SRIO_SIGNEL_MSG_RESP_INFO;


//多包消息应答报文
typedef struct srio_multi_msg_resp_info
{
	unsigned char nMsgSeq : 4;
	unsigned char nMBox : 2;
	unsigned char nLetter : 2;
}SRIO_MULTI_MSG_RESP_INFO;


//MSG 应答报文Info
typedef union srio_msg_resp_info
{
	SRIO_SIGNEL_MSG_RESP_INFO stSigMsgInfo;
	SRIO_MULTI_MSG_RESP_INFO stMulMsgInfo;
	unsigned char nInfo;

}SRIO_MSG_RESP_INFO;

/*
	MESSAGE RESP 报文格式定义
*/
typedef struct srio_hello_msg_resp_pkt
{
	unsigned char	nInfo;
	unsigned char	nTTYPE : 4;
	unsigned char	nFTYPE : 4;

	unsigned char	nRes1 : 4;
	unsigned char	nCRF : 1;
	unsigned char	nPrio : 2;
	unsigned char	nRes2 : 1;

	unsigned char   nRes3 : 3;
	unsigned char   nErr : 1;
	unsigned char   nRes4 : 4;

	unsigned int	nRes5;
}SRIO_HELLO_MSG_RESP_PKT, *PSRIO_HELLO_MSG_RESP_PKT;


typedef struct srio_hello_resp_pkt
{
	unsigned char	nTarget;
	unsigned char	nTTYPE : 4;
	unsigned char	nFTYPE : 4;

	unsigned char	nRes1 : 4;
	unsigned char	nCRF : 1;
	unsigned char	nPrio : 2;
	unsigned char	nRes2 : 1;

	unsigned char   nErr : 4;		//GTX下复用为status，IPCore模式下为Err字段
	unsigned char   nRes4 : 4;

	unsigned int	nRes5;
}SRIO_HELLO_RESP_PKT, *PSRIO_HELLO_RESP_PKT;


//维护报文格式，仅用于GTX监控时，监控到的维护报文解析
typedef struct srio_maintenance_pkt
{
	unsigned char nRes;

	unsigned char nTTYPE : 4;
	unsigned char nFTYPE : 4;

	unsigned char nHopCount;

	unsigned char nStatus;	//应答状态，仅响应包有效
	unsigned char nSize;	//读写Size，仅请求包有效

	unsigned char nTid;		//SrcTID 或 targetTID
	//unsigned char nResv[3];	//保留

	unsigned int nCfgOffset;	//请求偏移

	//数据
}SRIO_MAINTENACE_PKT,*PSRIO_MAINTENACE_PKT;

//维护报文请求包
typedef struct srio_maintenance_req_pkt
{
	unsigned char nRes;

	unsigned char nTTYPE : 4;
	unsigned char nFTYPE : 4;

	unsigned char nSize;	//读写Size，仅请求包有效
	unsigned char nTid;		//SrcTID 或 targetTID

	unsigned int nHopCount:8;
	unsigned int nCfgOffset:24;	//请求偏移

}SRIO_MAINTENACE_REQ_PKT, *PSRIO_MAINTENACE_REQ_PKT;

//维护报文应答包,自定义按8字节对齐
typedef struct srio_maintenance_resq_pkt
{
	unsigned char nRes;

	unsigned char nTTYPE : 4;
	unsigned char nFTYPE : 4;

	unsigned char nStatus;	//应答状态，仅响应包有效
	unsigned char nTid;		//SrcTID 或 targetTID

	unsigned int nHopCount:8;
	unsigned int nResv:24;		//保留

								//数据
}SRIO_MAINTENACE_RESP_PKT, *PSRIO_MAINTENACE_RESP_PKT;


//流控包
typedef struct srio_flowctrl_pkt
{
	unsigned char nRes;

	unsigned char nTTYPE : 4;
	unsigned char nFTYPE : 4;

	unsigned char nRes1:4;
	unsigned char nXON_XOFF : 1;
	unsigned char nFAM : 3;

	unsigned char nFlowID : 7;
	unsigned char nSOC : 1;

	unsigned int nResv2 ;		//保留

}SRIO_FLOWCTRL_PKT, *PSRIO_FLOWCTRL_PKT;



/*
	iM监控回调函数类型
*/
typedef void (__stdcall *fun_iM_CallBack)(HANDLE hDev,						//句柄
										const pRapidIO_iM_PktInfo_st pInfo,	//监控报文信息
										const unsigned char * pData,		//监控报文数据
										void* context);						//回调参数

typedef void(__stdcall *fun_iM_Batch_CallBack)(HANDLE hDev,						//句柄
											const unsigned char *pPack, 		//DMA上传数据包
											unsigned int nLen,				//监控报文数据
											void* context);						//回调参数


/*
	SRIO通信上行接收报文回调函数类型
*/
typedef void(__stdcall * fun_PktRecv_CallBack)(HANDLE hDev,					//句柄 
											unsigned short nSrcID,			//源设备ID
											unsigned short nDstID,			//目的设备ID
											const unsigned char *pPack,		//上行接收报文
											unsigned int nPackLen,			//报文长度，包含RapidIO helloformat 协议帧头
											void * context);				//回调参数

/*
	NREAD类型报文接收回调函数类型
*/
typedef void(__stdcall *fun_NReadRecv_CallBack)(HANDLE hDev,							//句柄
												unsigned short nSrcID,					//源设备ID
												unsigned short nDstID,					//目的设备ID
												const SRIO_HELLO_NREAD_PKT *pNReadPkt,	//NREAD报文
												void * context);

/*
	NWrite报文接收回调函数类型
*/
typedef void(__stdcall *fun_NWriteRecv_CallBack)(HANDLE hDev,									//句柄
												unsigned short nSrcID,			//源设备ID
												unsigned short nDstID,							//设备ID
												const SRIO_HELLO_NWRITE_PKT *pNWritePkt,		//NWRITE报文信息
												const unsigned char *pData,unsigned short nLen,	//NWRITE负载数据、数据长度
												void * context);								//回调参数

/*
	NWriteR报文接收回调函数类型
*/
typedef void(__stdcall *fun_NWriteRRecv_CallBack)(HANDLE hDev,									//句柄
												 unsigned short nSrcID,			//源设备ID
												 unsigned short nDstID,							//设备ID
												 const SRIO_HELLO_NWRITE_R_PKT *pNWriteRPkt,	//NWRITE_R报文信息
												 const unsigned char *pData,unsigned short nLen,//NWRITE_R报文负载数据、数据长度
												 void * context);								//回调参数

/*
	SWrite报文接收回调函数类型
*/
typedef void(__stdcall *fun_SWriteRecv_CallBack)(HANDLE hDev,										//句柄
												unsigned short nSrcID,								//源设备ID
												unsigned short nDstID,								//设备ID
												const SRIO_HELLO_SWRITE_PKT *pSWritePkt,			//SWRITE报文信息
												const unsigned char *pData, unsigned short nLen,	//SWRITE 报文负载数据、数据长度
												void * context);									//回调参数

/*
	DoorBell报文接收回调函数类型
*/
typedef void(__stdcall *fun_DoorBellRecv_CallBack)(HANDLE hDev,								//句柄
												 unsigned short nSrcID,			//源设备ID
												  unsigned short nDstID,					//设备ID
												  const SRIO_HELLO_DB_PKT *pDoorBellPkt,	//DoorBell报文信息 
												  void * context);							//回调参数

/*
	RESP Width NO Data报文接收回调函数类型
*/
typedef void(__stdcall *fun_RespNDRecv_CallBack)(HANDLE hDev,							//句柄
												unsigned short nSrcID,			//源设备ID
												unsigned short nDstID,					//设备ID
												const SRIO_HELLO_RESP_PKT *pRespNDPkt,	//不带数据应答报文
												void * context);						//回调参数

/*
	RESP Width Data报文接收回调函数类型
*/
typedef void(__stdcall *fun_RespWDRecv_CallBack)(HANDLE hDev,							//句柄 
												unsigned short nSrcID,			//源设备ID
												unsigned short nDstID,					//设备ID
												const SRIO_HELLO_RESP_PKT *pRespWDPkt,	//带数据应答报文
												const unsigned char *pData,				//负载数据
												unsigned short nLen,					//长度
												void * context);						//回调参数


/*
	MESSAGE RESP报文接收回调函数
*/																			
												
typedef void(__stdcall *fun_RespMsg_CallBack)(HANDLE hDev,
												unsigned short nSrcID,
												unsigned short nDstID,
												const SRIO_HELLO_MSG_RESP_PKT *pMsgRespPkt,
	
												void *context);
/*
	MESSAGE 报文接收回调函数
*/
typedef void(__stdcall *fun_Msg_CallBack)(HANDLE hDev,
											unsigned short nSrcID,
											unsigned short nDstID,
											const SRIO_HELLO_MSG_PTK *pMsgPkt,
											const unsigned char *pData,				//负载数据
											unsigned short nLen,					//长度
											void *context);


/*
	响应超时回调函数类型
*/
typedef void(__stdcall *fun_RespTimeOut_CallBack)(HANDLE hDev,							//句柄 
												unsigned char nPktType,					//命令报文类型
												unsigned short nDstID,					//设备ID
												unsigned char  nTID,					//命令报文TID
												void * context);						//回调参数




/************************************************************************/
/*                   硬件板卡管理相关定义                                 */
/************************************************************************/
//枚举设备
extern int __stdcall SRIO_EnumDevice(pDevNode_st* ppDevList);

//删除设备列表
extern void __stdcall SRIO_FreeDevList(pDevNode_st pDevList);

//打开当前设备
extern int __stdcall SRIO_AttachDevice(const pDevNode_st pDevInfo, HANDLE* pHandleDev);

//关闭当前设备
extern int __stdcall SRIO_DetachDevice(HANDLE hDev);





/************************************************************************/
/*				    		通信功能相关定义                              */
/************************************************************************/
/*
	Func:
		设置应答报文的超时时间，初始值为1000ms
	Param:
		nTimeOut：超时时间（ms）
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_SUCCESS：成功
*/
extern int __stdcall SRIO_SetRespTimeOut(HANDLE hDev, unsigned short nTimeOut);

/*
	Func:
		设置自身设备ID，初始设备ID为0x12
	Param:
		hDev	设备句柄
		nID		设备ID
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_SUCCESS：成功	
*/
extern int __stdcall SRIO_SetSelfDevID(HANDLE hDev,unsigned short nID);

/*
	Func:
		获取自身设备ID
	Param:
		hDev	设备句柄
		nID		设备ID
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_SUCCESS：成功
*/
extern int __stdcall SRIO_GetSelfDevID(HANDLE hDev, unsigned short *pID);



/*
	Func:
		设置TID模式，默认采用自动管理模式
	Param:
		hDev	设备句柄
		nMode	TID使用模式，取值TID_USE_MANUAL_MODE、TID_USE_AUTO_MODE
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_SUCCESS：成功		
*/
extern int __stdcall SRIO_SetTIDMode(HANDLE hDev ,unsigned char nMode);


/*
	Func:
		设置TID可使用最大使用值，仅TID采用自动模式下有效，默认最大值255
	Param:
		hDev：设备句柄
		nMaxTid：TID最大可用值
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_SUCCESS：成功
*/
extern int  __stdcall SRIO_SetMaxTid(HANDLE hDev,unsigned char nMaxTid);

/*
	Func:
		NREAD报文发送函数
	Param:
		hDev：  设备句柄
		nDstID：目的设备ID
		nTID：  SrcTID,仅TID管理采用手动模式下输入有效
		nAddr： NRead地址
		nSize： 长度,取值8,16,32,64,96,128,160,192,224,256
		nPrio： 优先级
		nCRF:   CRF
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_ERR_DOWN_DMA_BUF_FULL:下行DMA内存已满，硬件未取数据
		RES_SUCCESS：成功
*/
extern int __stdcall SRIO_NReadPktSend(HANDLE hDev, 
									   unsigned short nDstID,
									   unsigned char nTID,
									   unsigned __int64 nAddr,
									   unsigned short nSize,
									   unsigned char nPrio,
									   unsigned char nCRF);

/*
	Func:
		NWRITE类型报文发送函数
	Param:
		hDev：  设备句柄
		nDstID：目的设备ID
		nTID：  SrcTID,仅TID管理采用手动模式下输入有效
		nAddr： NWrite地址
		pBuf：  发送数据Buffer
		nSize： 长度,取值8,16,32,64,128,256
		nPrio： 优先级
		nCRF:   CRF
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_ERR_DOWN_DMA_BUF_FULL:下行DMA内存已满，硬件未取数据
		RES_SUCCESS：成功

*/
extern int __stdcall SRIO_NWritePktSend(HANDLE hDev, 
										unsigned short nDstID,
										unsigned char nTID,
										unsigned __int64 nAddr, 
										unsigned char *pBuf,
										unsigned short nSize,
										unsigned char nPrio, 
										unsigned char nCRF);

/*
	Func:
		NWRITE类型报文批量发送函数，内部按256拆包
	Param:
		hDev：  设备句柄
		nDstID：目的设备ID
		nTID：  SrcTID,仅TID管理采用手动模式下输入有效
		nAddr： NWrite地址
		bAddrAdd:	地址是否自动累加，0 否  1 是
		pBuf：  发送数据Buffer
		nLen： 数据长度,最大4K，由驱动最大包长度决定，尾包剩余长度已符合NWRITE单包发送时的长度要求
		nPrio： 优先级
		nCRF:   CRF
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_ERR_DOWN_DMA_BUF_FULL:下行DMA内存已满，硬件未取数据
		RES_SUCCESS：成功
*/
extern int __stdcall SRIO_Batch_NWritePktSend(HANDLE hDev,
										unsigned short nDstID,
										unsigned char nTID,
										unsigned __int64 nAddr,
										unsigned char bAddrAdd,
										unsigned char *pBuf,
										unsigned int nLen,
										unsigned char nPrio,
										unsigned char nCRF,
										unsigned int *pSendLen);


/*
	Func:
		SWRITE报文发送函数
	Param：
		hDev：  设备句柄
		nDstID：目的设备ID
		nAddr： SWrite地址
		pBuf：  发送数据Buffer
		nSize： 长度,取值8,16,32,64,128,256
		nPrio： 优先级
		nCRF:   CRF
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_ERR_DOWN_DMA_BUF_FULL:下行DMA内存已满，硬件未取数据
		RES_SUCCESS：成功
*/
extern int __stdcall SRIO_SWritePktSend(HANDLE hDev, 
										unsigned short nDstID,						
										unsigned __int64 nAddr, 
										unsigned char *pBuf,
										unsigned short nLen,
										unsigned char nPrio , 
										unsigned char nCRF);

/*
	Func:
		SWRITE报文批量发送函数
	Param：
		hDev：  设备句柄
		nDstID：目的设备ID
		nAddr： SWrite地址
		bAddrAdd:	地址是否累加
		pBuf：  发送数据Buffer
		nLen：  数据长度,最大4K，由驱动最大包长度决定，尾包剩余长度已符合SWRITE单包发送时的长度要求
	nPrio： 优先级
	nCRF:   CRF
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_ERR_DOWN_DMA_BUF_FULL:下行DMA内存已满，硬件未取数据
		RES_SUCCESS：成功
*/
extern int __stdcall SRIO_Batch_SWritePktSend(HANDLE hDev,
											unsigned short nDstID,
											unsigned __int64 nAddr,
											unsigned char bAddrAdd,
											unsigned char *pBuf,
											unsigned int nLen,
											unsigned char nPrio,
											unsigned char nCRF,
											unsigned int *pSendLen);

/*
	Func:
		NWRITE_R类型报文发送函数
	Param：
		hDev：  设备句柄
		nDstID：目的设备ID
		nTID：  SrcTID,仅TID管理采用手动模式下输入有效
		nAddr： NWrite_R地址
		
		pBuf：  发送数据Buffer
		nLen：  长度,取值8,16,32,64,128,256
		nPrio： 优先级
		nCRF:   CRF
	Return：
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_ERR_DOWN_DMA_BUF_FULL:下行DMA内存已满，硬件未取数据
		RES_SUCCESS：成功

*/
extern int __stdcall SRIO_NWriteRPktSend(HANDLE hDev, 
										unsigned short nDstID,
										unsigned char nTID,
										unsigned __int64 nAddr, 
										unsigned char *pBuf,
										unsigned short nLen,
										unsigned char nPrio , 
										unsigned char nCRF );

/*
	Func:
		NWRITE_R类型报文发送函数
	Param：
		hDev：  设备句柄
		nDstID：目的设备ID
		nTID：  SrcTID,仅TID管理采用手动模式下输入有效
		nAddr： NWrite_R地址

		pBuf：  发送数据Buffer
		nLen：  长度,取值8,16,32,64,128,256
		nPrio： 优先级
		nCRF:   CRF
	Return：
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_ERR_DOWN_DMA_BUF_FULL:下行DMA内存已满，硬件未取数据
		RES_SUCCESS：成功
*/
extern int __stdcall SRIO_Batch_NWriteRPktSend(HANDLE hDev,
												unsigned short nDstID,
												unsigned char nTID,
												unsigned __int64 nAddr,
												unsigned char bAddrAdd,
												unsigned char *pBuf,
												unsigned int nLen,
												unsigned char nPrio,
												unsigned char nCRF,
												unsigned int *pSendLen);





/*
	Func:
		DOORBELL报文发送
	Param:
		hDev：    设备句柄
		nDstID：  目的设备ID
		nTID：    SrcTID,仅TID管理采用手动模式下输入有效
		nInfoMSB: infoMSB
		nInfoLSB: infoLSB
		nPrio：   优先级
		nCRF:     CRF
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_ERR_DOWN_DMA_BUF_FULL:下行DMA内存已满，硬件未取数据
		RES_SUCCESS：成功

*/
extern int __stdcall SRIO_DoorBellPktSend(HANDLE hDev, 
										  unsigned short nDstID,
										  unsigned char nTID,
										  unsigned char nInfoMSB, 
										  unsigned char nInfoLSB, 
										  unsigned char nPrio, 
										  unsigned char nCRF );

/*
	Func:
		发送带负载数据的响应报文函数
	Param:
		hDev：  设备句柄
		nDstID：目的设备ID
		nTID：  与命令报文TID相同
		pBuf：  发送数据Buffer
		nLen：  长度
		nErr：  应答错误标识
		nPrio： 优先级,命令报文优先级加1
		nCRF:   CRF
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_ERR_INVALID_PARAM：无效参数
		RES_ERR_DOWN_DMA_BUF_FULL:下行DMA内存已满，硬件未取数据
		RES_SUCCESS：成功

*/
extern int __stdcall SRIO_RespWithDataPktSend(HANDLE hDev, 
											  unsigned short nDstID,
											  unsigned char nTID, 
											  unsigned char *pBuf,
											  unsigned short nLen,
											  unsigned char nErr,
											  unsigned char nPrio, 
											  unsigned char nCRF);


/*
	Func:
		发送不带数据的响应报文
	Param:
		hDev：  设备句柄
		nDstID：目的设备ID
		nTID：  与命令报文TID相同
		nErr：  应答错误标识
		nPrio： 优先级,命令报文优先级加1
		nCRF:   CRF
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_SUCCESS：成功

*/
extern int __stdcall SRIO_RespWithNoDataPktSend(HANDLE hDev,
												unsigned short nDstID,
												unsigned char nTID,
												unsigned char nErr ,
												unsigned char nPrio ,
												unsigned char nCRF);




/*
	Func:
		发送不带数据的响应报文
	Param:
		hDev：  设备句柄
		nDstID：目的设备ID
		nTID：  与命令报文TID相同
		nErr：  应答错误标识
		nPrio： 优先级,命令报文优先级加1
		nCRF:   CRF
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_SUCCESS：成功

*/
extern int __stdcall SRIO_MsgRespPktSend(HANDLE hDev,
												unsigned short nDstID,
												unsigned char nInfo,
												unsigned char nErr ,
												unsigned char nPrio,
												unsigned char nCRF );





/*
	Func:
		发送MESSAGE报文
	Param:
		hDev：     设备句柄
		nDstID：	   目的设备ID
		nMsgLen：  消息报文总个数
		nMsgSeq：  消息报文序列
		nMailBox： 邮箱号
		nLtr:	   信封号
		nLen:	   Message数据长度
		nPrio:	   优先级
		nCRF:      CRF
	Return:
		RES_ERR_INVALID_HANDLE：无效的设备句柄
		RES_SUCCESS：成功

*/

extern int __stdcall SRIO_MessagePktSend(HANDLE hDev,
										unsigned short nDstID,
										unsigned char nMsgLen,
										unsigned char nMsgSeq,
										unsigned char nMailBox,
										unsigned char nLtr,
										unsigned char *pBuf,
										unsigned short nSize,
										unsigned char nPrio,
										unsigned char nCRF);

/*
	批量发送MESSAGE报文

*/
extern int __stdcall SRIO_Batch_MessagePktSend(HANDLE hDev,
										unsigned short nDstID,
										unsigned char nMsgLen,
										unsigned char nMsgSeq,
										unsigned char nMailBox,
										unsigned char nLtr,
										unsigned char *pBuf,
										unsigned int  nLen,
										unsigned char nPrio,
										unsigned int *pSendLen);
	


//注册上行命令报文回调函数
extern int __stdcall SRIO_Register_PktRecv_CallBack(HANDLE hDev, fun_PktRecv_CallBack pFun, void* context);

//注册上行NREAD报文接收回调函数
extern int __stdcall SRIO_Register_NReadPkt_RecvCallBack(HANDLE hDev, fun_NReadRecv_CallBack pFun, void* context);

//注册上行NWRITE报文接收回调函数
extern int __stdcall SRIO_Register_NWritePkt_RecvCallBack(HANDLE hDev, fun_NWriteRecv_CallBack pFun, void* context);

//注册上行NWRIT_R报文接收回调函数
extern int __stdcall SRIO_Register_NWriteRPkt_RecvCallBack(HANDLE hDev, fun_NWriteRRecv_CallBack pFun, void* context);

//注册上行SWRITE报文接收回调函数
extern int __stdcall SRIO_Register_SWritePkt_RecvCallBack(HANDLE hDev, fun_SWriteRecv_CallBack pFun, void* context);

//注册上行DOORBELL报文接收回调函数
extern int __stdcall SRIO_Register_DoorBellPkt_RecvCallBack(HANDLE hDev, fun_DoorBellRecv_CallBack pFun, void* context);

//注册上行不带数据应答报文接收回调函数
extern int __stdcall SRIO_Register_RespNDPkt_RecvCallBack(HANDLE hDev, fun_RespNDRecv_CallBack pFun, void* context);

//注册MESSAGE接收回调函数
extern int __stdcall SRIO_Register_MsgPkt_RecvCallBack(HANDLE hDev, fun_Msg_CallBack pFunc, void *context);

//注册上行带数据应答报文接收回调函数
extern int __stdcall SRIO_Register_RespWDPkt_RecvCallBack(HANDLE hDev, fun_RespWDRecv_CallBack pFun, void* context);

//注册应答超时回调函数
extern int __stdcall SRIO_Register_RespTimeOut_RecvCallBack(HANDLE hDev, fun_RespTimeOut_CallBack pFun, void* context);

//4字节转换大端转小端
extern SRIO_UINT32 __stdcall SRIO_TransByteDword(SRIO_UINT32 nData);

//2字节转换大端转小端
extern SRIO_UINT16  __stdcall SRIO_TransByteWord(SRIO_UINT16 nData);

extern SRIO_UINT32 __stdcall SRIO_CheckDownCachePacketCnt(HANDLE hDev);



/************************************************************************/
/*					监控功能相关定义                                     */
/************************************************************************/
//上行iM回调函数
extern int __stdcall SRIO_RegisteriMCallBack(HANDLE hDev, fun_iM_CallBack pFun, void* conetxt);
extern int  __stdcall SRIO_RegisteriMBatchCallBack(HANDLE hDev, fun_iM_Batch_CallBack pFun, void * conetxt);

//禁止或使能CHA状态设置
extern int __stdcall SRIO_SetiMCHAState(HANDLE hDev, int nData);

//禁止或使能CHB状态设置
extern int __stdcall SRIO_SetiMCHBState(HANDLE hDev, int nData);

//GTX监控模式下设置地址位宽
extern int __stdcall SRIO_GTXSetDevIDWidth(HANDLE hDev, unsigned char  nWidth);

//GTX监控模式下设置扩展地址位宽
extern int __stdcall SRIO_GTXSetExAddrWidth(HANDLE hDev, unsigned char nUseExtendAddr);

extern int __stdcall SRIO_GetDevCapInfo(HANDLE hDev, pSRIO_Board_Capacity_st pInfo);

/************************************************************************/
/*                    维护报文功能相关定义                              */
/************************************************************************/
//维护报文，本地读请求
SRIO_RESULT __stdcall SRIO_ReadLocalCfgSpace(HANDLE hDev, unsigned int nOffsetAddr, unsigned int *pData, unsigned int *pStatus);

//维护报文，本地写请求
SRIO_RESULT __stdcall SRIO_WriteLocalCfgSpace(HANDLE hDev, unsigned int nOffsetAddr, unsigned int nData, unsigned int *pStatus);

//维护报文，远端读请求
SRIO_RESULT __stdcall SRIO_ReadRemoteCfgSpace(HANDLE hDev, unsigned short nDestAddr, unsigned int nOffsetAddr, unsigned int *pData, unsigned int *pStatus);

//维护报文，远端写请求
SRIO_RESULT __stdcall SRIO_WriteRemoteCfgSpace(HANDLE hDev, unsigned short nDestAddr, unsigned int nOffsetAddr, unsigned int nData, unsigned int *pStatus);

//维护报文，交换机读请求
SRIO_RESULT __stdcall SRIO_ReadSwitchCfgSpace(HANDLE hDev, unsigned int nOffsetAddr, unsigned int *pData, unsigned int *pStatus);

//维护报文，交换机写请求
SRIO_RESULT __stdcall SRIO_WriteSwitchCfgSpace(HANDLE hDev, unsigned int nOffsetAddr, unsigned int nData, unsigned int *pStatus);

//维护报文，多级交换机写请求
SRIO_RESULT __stdcall SRIO_WriteMultSwitchCfgSpace(HANDLE hDev, unsigned short nHopCnt, unsigned short nDstID, unsigned int nOffsetAddr, unsigned int nData, unsigned int *pStatus);

//维护报文，多级交换机读请求
SRIO_RESULT __stdcall SRIO_ReadMultSwitchCfgSpace(HANDLE hDev, unsigned short nHopCnt, unsigned short nDstID, unsigned int nOffsetAddr, unsigned int *pData, unsigned int *pStatus);



/************************************************************************/
/*                   端口状态获取功能相关定义，适用于仿真卡和监控卡                              */
/************************************************************************/

//A B通道的状态获取，适用于监控卡
//设备端口A Link状态
SRIO_RESULT __stdcall SRIO_GetPortALinkStatus(HANDLE hDev, unsigned int *pStatus);

//设备端口A Err状态
SRIO_RESULT __stdcall SRIO_GetPortAErrStatus(HANDLE hDev, unsigned int *pStatus);

//设备端口A Lane状态
SRIO_RESULT __stdcall SRIO_GetPortALaneStatus(HANDLE hDev, unsigned int *pStatus);

//设备端口B Lane状态
SRIO_RESULT __stdcall SRIO_GetPortBLaneStatus(HANDLE hDev, unsigned int *pStatus);

//设备端口B Link状态
SRIO_RESULT __stdcall SRIO_GetPortBLinkStatus(HANDLE hDev, unsigned int *pStatus);

//设备端口B Err状态
SRIO_RESULT __stdcall SRIO_GetPortBErrStatus(HANDLE hDev, unsigned int *pStatus);


//适配监控设备获取端口link模式 1x、4x
SRIO_RESULT __stdcall SRIO_BMGetPortModeStatus(HANDLE hDev, unsigned char nCh, unsigned int *pStatus);

/*
	Port Init状态获取
*/

SRIO_RESULT __stdcall SRIO_GetPortModeStatus(HANDLE hDev, unsigned int *pStatus);
SRIO_RESULT __stdcall SRIO_GetBMPortModeStatus(HANDLE hDev, int nSrioCh, unsigned int *pStatus);

/*
	Port LINK状态获取
		1 LINK
		0 NO LINK
*/
SRIO_RESULT __stdcall SRIO_GetPortLinkStatus(HANDLE hDev, unsigned int *pStatus);
SRIO_RESULT __stdcall SRIO_GetBMPortLinkStatus(HANDLE hDev, int nSrioCh,  unsigned int *pStatus);


/*
	Port ERR状态获取
	1 出现通信ERR
	0 未出现
*/
SRIO_RESULT __stdcall SRIO_GetPortErrStatus(HANDLE hDev, unsigned int *pStatus);
SRIO_RESULT __stdcall SRIO_GetBMPortErrStatus(HANDLE hDev, int nSrioCh, unsigned int *pStatus);

/*
	Port LANE状态获取
		1 LANE正常
		0 异常
*/
SRIO_RESULT __stdcall SRIO_GetPortLaneStatus(HANDLE hDev, unsigned int *pStatus);
SRIO_RESULT __stdcall SRIO_GetBMPortLaneStatus(HANDLE hDev, int nSrioCh, unsigned int *pStatus);

/*
	针对于仿真开关、监控反压、攒包添加相关接口
*/
SRIO_RESULT __stdcall SRIO_SetDevEnableSIM(HANDLE hDev, unsigned int nEnable);
SRIO_RESULT __stdcall SRIO_GetDevEnableSIM(HANDLE hDev, unsigned int *pEnable);
SRIO_RESULT __stdcall SRIO_SetUpWaiteSize(HANDLE hDev, unsigned int nValue);
SRIO_RESULT __stdcall SRIO_GetUpWaiteSize(HANDLE hDev, unsigned int *pValue);


SRIO_RESULT __stdcall SRIO_EnBMCollectCtrl(HANDLE hDev, unsigned int nEn);
SRIO_RESULT __stdcall SRIO_EnBMChCollectCtrl(HANDLE hDev, int nSrioCh, unsigned int nEn);
SRIO_RESULT __stdcall SRIO_GetBMChCollectCtrl(HANDLE hDev, int nSrioCh, unsigned int* nValue);

SRIO_RESULT __stdcall SRIO_EnBMFlowCtrl(HANDLE hDev, unsigned int nEn);
SRIO_RESULT __stdcall SRIO_GetBMFlowCtrlSatus(HANDLE hDev, unsigned int *pValue);
SRIO_RESULT __stdcall SRIO_ManuFlowCtrlSatus(HANDLE hDev, unsigned int *pValue);

//读写寄存器
extern int __stdcall SRIO_ReadBarRegisterDword(HANDLE hDev, unsigned int nBar, unsigned int nOffset, unsigned int* pRead);
extern int __stdcall SRIO_WriteBarRegisterDword(HANDLE hDev, unsigned int nBar, unsigned int nOffset, unsigned int nWrite);

/************************************************************************/
/* 复位管理                                                                     */
/************************************************************************/

extern int __stdcall SRIO_GetAutoResetStatus(HANDLE hDev, unsigned int *pStatus);
extern int __stdcall SRIO_EnableAutoReset(HANDLE hDev, BOOL bEnable);
extern int __stdcall SRIO_EnableDevAutoReset(HANDLE hDev, BOOL bEnable);
extern int __stdcall SRIO_ManualReset(HANDLE hDev);
extern int __stdcall SRIO_DevReset(HANDLE hDev);
extern int __stdcall SRIO_EnablePortAAutoReset(HANDLE hDev, BOOL bEnable);
extern int __stdcall SRIO_EnablePortBAutoReset(HANDLE hDev, BOOL bEnable);
extern int __stdcall SRIO_GetDevAutoResetSatus(HANDLE hDev, unsigned int *pStatus);
extern int __stdcall SRIO_ManualResetCh(HANDLE hDev,unsigned char nCh);
/*
******************************************************************************************************
以下函数是针对RapidIO故障注入封装的函数接口
******************************************************************************************************
*/

/************************************************************************/
/* 故障注入-复位寄存器管理                                                                    */
/************************************************************************/
SRIO_RESULT __stdcall SRIO_ResetMatchInjectRegist(HANDLE hDev, unsigned int nBar);//复位匹配注入寄存器

/************************************************************************/
/* 故障注入-匹配寄存器管理                                                                    */
/************************************************************************/
SRIO_RESULT __stdcall SRIO_WriteMatchNum(HANDLE hDev, unsigned int nBar, int LinkRoute, int nChNum, unsigned int nMatchNum);//写匹配次数
SRIO_RESULT __stdcall SRIO_WriteMatchStrategy(HANDLE hDev, unsigned int nBar, int LinkRoute, int nChNum, int nCondetionSel, int nOperate, int nWordOffset, unsigned int nMask, unsigned int nValue);//匹配策略


/************************************************************************/
/* 故障注入-注入寄存器管理                                                                    */
/************************************************************************/

SRIO_RESULT __stdcall SRIO_WriteInjectionStrategy(HANDLE hDev, unsigned int nBar, int LinkRoute, int nChNum, int nWordOffset, unsigned int nMask, unsigned int nValue);//注入策略
SRIO_RESULT __stdcall SRIO_WriteInjectionCrcReplace(HANDLE hDev, unsigned int nBar, int LinkRoute, int nChNum, int nCrc1, int nCrc2);//注入CRC替换策略



/************************************************************************/
/* 故障注入-整体控制寄存器                                                                    */
/************************************************************************/
SRIO_RESULT __stdcall SRIO_SetFaultInjectMode(HANDLE hDev, unsigned int nBar);//设置成故障注入模式
SRIO_RESULT __stdcall SRIO_WriteDelPacket(HANDLE hDev, unsigned int nBar, int LinkRoute, int nChNum, int nDelFlag);//删除寄存器
SRIO_RESULT __stdcall SRIO_WriteCrcUpdate(HANDLE hDev, unsigned int nBar, int LinkRoute, int nChNum, int nUpdateFlag);//CRC更新寄存器
SRIO_RESULT __stdcall SRIO_WriteCrcReplaceEnable(HANDLE hDev, unsigned int nBar, int LinkRoute, int nChNum, int nCrcReplaceFlag);//CRC替换寄存器

/************************************************************************/
/* 故障注入-统计信息（以通道为单位）                                                                 */
/************************************************************************/
SRIO_RESULT __stdcall SRIO_GetRegistData(HANDLE hDev, unsigned int nBar, int LinkRoute, unsigned int nAddrData);//获得寄存器数值
SRIO_RESULT __stdcall SRIO_GetMatchNum(HANDLE hDev, unsigned int nBar, int LinkRoute, int nMatch_Num);//获得该通道的匹配次数
SRIO_RESULT __stdcall SRIO_GetUploadPacketNum(HANDLE hDev, unsigned int nBar, int LinkRoute);//获得上传数据包
SRIO_RESULT __stdcall SRIO_GetLossPacketNum(HANDLE hDev, unsigned int nBar, int LinkRoute);//获得丢包次数（未上传）
SRIO_RESULT __stdcall SRIO_GetRcvNum(HANDLE hDev, unsigned int nBar, int LinkRoute);//获得接收次数  


/**************************************CETC10 API************************************/
/* 10s定制API接口
/************************************************************************************/
typedef struct _DEVICE_INFO_
{
	unsigned int nCardId : 16;
	unsigned int nChlCount : 16;
}DevInfo_st, *pDevInfo_st;


typedef void(*msgRecvProc)(unsigned int*pData);

//功能：		使能或禁用某个通道
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			int isEnable: 0:禁用； 1：使能；
//返回值		0：成功；  非0：失败
extern int __stdcall rioPortSwitch(short portId, int isEnable);

//功能：		检测所有设备
//参数说明：	pInfo：设备信息（数组）	nLen：数组长度	
//返回值：	0：成功	非0：失败
extern int __stdcall rioScanCard(pDevInfo_st pInfo, unsigned char nLen);

//功能：		RIO初始化
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//返回值		0：成功；  非0：失败
extern int __stdcall rioInit(short portId);

//功能：		关闭某个RIO板卡
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//返回值		0：成功；  非0：失败
extern int __stdcall rioClose(short portId);

//功能：		本节点被动NWRITE时获取本节点的被写缓冲区地址，缓冲区大小1MB，被写入时不要超过1MB
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			localRegisionStart:传入的映射地址
//			rioRegionStart:SRIO总线地址
//			regioLen:被写缓冲区长度
//返回值		0：成功；  非0：失败
extern int __stdcall rioMemZnbMap(short portId, unsigned long long localRegisionStart, unsigned int rioRegionStart, int regioLen);

//功能：		本节点主动发送NREAD
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			short destID: 对端ID
//			rioRegionStart：对端被读取的物理地址，若对本板卡进行NREAD此变量要填0
//			void* pBlkBuff: 本节点用户接收缓冲区
//			int Length_byte: 读取字节数，不要超过1MB
//返回值		0：成功；  非0：失败
extern int __stdcall rioNread(short portId, short destID, unsigned int rioRegionStart, unsigned char* pBlkBuff, int Length_byte);

//功能：		本节点主动发送NWRITE
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			short destID: 对端ID
//			rioRegionStart：对端接收物理地址，若对本板卡进行NWRITE此变量要填0
//			void* pBlkBuff: 本节点用户发送缓冲区
//			int Length_byte: 读取字节数，不要超过1MB
//			BOOL resp: 0:底层调用Nwrite； 1:底层调用Nwrite-R
//返回值		0：成功；  非0：失败
extern int __stdcall rioNwrite(short portId, short destID, unsigned int rioRegionStart, unsigned char* pBlkBuff, int Length_byte, BOOL resp);

//功能：		接收NWRITE
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			short pSrcID: 接收消息的源端口号
//			char* pData: 接收缓冲区
//			int* pDataLen: 指定接收字节数
//			int nTimeout: 等待超时时间，单位ms，0xffffffff表示永久等待
//			BOOL resp: 0:底层获取Nwrite； 1:底层获取Nwrite-R
//返回值		0：成功；  非0：失败
extern int __stdcall rioRecvNwrite(short portId, unsigned short* pSrcID, unsigned char* pData, unsigned int* pDataLen, unsigned int nTimeout, BOOL resp);

//功能：		本节点主动发送DOORBELL
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			short destID: 对端ID
//			unsigned short dbellInfo：doorbell information,双字节都有效
//返回值		0：成功；  非0：失败
extern int __stdcall rioDbellSend(short portId, short destID, unsigned short dbellInfo);

//功能：		接收DOOBELL
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			short* srcID: 获取到的DOORBELL SOURCE ID
//			unsigned short* dbinfo：获取到的DOORBELL INFO
//			unsigned int nTimeout: 等待超时时间，单位ms，0xffffffff表示永久等待
//返回值		0：成功；  非0：失败
extern int __stdcall rioDbellRecv(short portId, short* pSrcID, unsigned short* pDbinfo, unsigned int nTimeout);

//功能：		本节点主动发送MESSAGE
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			short destID: 对端ID
//			char* pData: 本节点用户发送缓冲区
//			int Length_byte: 读取字节数，不要超过1MB
//返回值		0：成功；  非0：失败
extern int __stdcall rioMsgSend(short portId, short destID, char* pData, int Length_byte);

//功能：		本节点接收MESSAGE
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			short pSrcID: 接收消息的源端口号
//			char* pData: 接收缓冲区
//			int* pDataLen: 指定接收字节数
//			int nTimeout: 等待超时时间，单位ms，0xffffffff表示永久等待
//返回值		0：成功；  非0：失败
extern int __stdcall rioMsgRecv(short portId, unsigned short* pSrcID, unsigned char* pData, unsigned int* pDataLen, unsigned int nTimeout);

//功能：		设置本节点RIO ID
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			unsigned short nID: 设置本节点的设备ID
//返回值		0：成功；  非0：失败
int __stdcall SetRioDeviceId(short portId, unsigned short nID);

//功能：		获取本节点RIO ID
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			unsigned short* pID: 返回本节点的设备ID
//返回值		0：成功；  非0：失败
int __stdcall getRioDeviceId(short portId, unsigned short* pID);

//功能：    获取某个SRIO通道状态
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			unsigned int* pFpgaVer: FPGA版本，如0x10 表示v1.0,0x11表示V1.1
//			unsigned char* pFPGAIs4x_1x：1表示固化的是1xFPGA逻辑，4表示固化的是4xFPGA逻辑
//			unsigned char* pCurretIs4x_1x: 1表示SRIO实际连接成了1x，0表示实际连成了4x
//			unsigned char* pLinkSt: 0表示没连上，1表示连上了
//返回值		0：成功；  非0：失败
extern int __stdcall getRioLinkStatus(short portId, unsigned int* pFpgaVer, unsigned char* pFPGAIs4x_1x, unsigned char* pCurretIs4x_1x, unsigned char* pLinkSt);

//功能：		本节点配置写
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			unsigned int offset： 寄存器偏移地址
//			unsigned int data：寄存器值
//返回值		0：成功；  非0：失败 
extern int __stdcall rioWriteLocalReg(short portId, unsigned int offset, unsigned int data);

//功能：		本节点配置读
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			unsigned int offset： 寄存器偏移地址
//			unsigned int* pData： 读出的寄存器值
//返回值		0：成功；  非0：失败
extern int __stdcall rioReadLocalReg(short portId, unsigned int offset, unsigned int* pdata);

//功能：		远端节点配置写
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			short DestId: 对端ID
//			unsigned int offset： 寄存器偏移地址
//			unsigned int data：寄存器值
//返回值		0：成功；  非0：失败 
extern int __stdcall rioWriteRemoteReg(short portId, short DestId, unsigned int offset, unsigned int data);

//功能：		远端节点配置写
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//			short DestId: 对端ID
//			unsigned int offset： 寄存器偏移地址
//			unsigned int* pData： 读出的寄存器值
//返回值		0：成功；  非0：失败 
extern int __stdcall rioReadRemoteReg(short portId, short DestId, unsigned int offset, unsigned int* pData);

//功能：		复位某个SRIO通道
//参数说明： short portId: 板卡通道号，从0开始，多张板卡情况，顺序递增排号，如卡1:0~7，卡2:8-15
//返回值		0：成功；  非0：失败
extern int __stdcall rioReset(short portId);


extern int __stdcall rioMsgRecvCallBackReg(msgRecvProc CallBackFunc);

#ifdef __cplusplus
}
#endif


#endif