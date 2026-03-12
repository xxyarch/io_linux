/***************************************************************************************
* File Name : WTAPI_SRIO_COM.h
* Version   : 
*   2.0.0 -- 与1.X.X版本从硬件到软件完全不同，API接口重新设计。
*
***************************************************************************************/


#ifndef __WTAPI_SRIO_COM_H
#define __WTAPI_SRIO_COM_H

#define _SRIO_LITTLE_ENDIAN	// 小端

#if defined(_WIN32)
#include <Windows.h>
#include<basetsd.h>
#include<winnt.h>
#else
typedef unsigned char       UINT8,  *PUINT8;
typedef          char       INT8,   *PINT8;
typedef unsigned short      UINT16, *PUINT16;
typedef          short      INT16,  *PINT16;
typedef unsigned int        UINT32, *PUINT32;
typedef          int        INT32,  *PINT32;
typedef unsigned long long  UINT64, *PUINT64;
typedef          long long  INT64,  *PINT64;
typedef void				VOID,   *PVOID;

typedef uinon _ULARG_INTEGER
{
	struct {
		UINT32 LowPart;
		UINT32 HighPart;
	};
	UINT64 QuadPart
}ULARGE_INTEGER, *PULARGE_INTEGER;

typedef void *HANDLE;
typedef HANDLE *PHANDLE;

#endif

#if defined(_BUILD_SRIO_API_DLL)
#define	API_EXPORT
#else
#define	API_EXPORT
#endif

#define	FUNC_CALL __stdcall

#define SRIO_MAX_DEV		    8	///< 设备数量上限
#define SRIO_MAX_CH  		    4	///< 每个设备通道上限
#define SRIO_MAX_WIN  		    4	///< 窗口个数

// 错误代码
#define SRIO_API_SUCCESS		0
#define SRIO_ERR_PARAM  		-100	///< 传递参数错误
#define SRIO_ERR_MALLOC  		-101	///< 内存申请失败
#define SRIO_ERR_DEV_NOTOPEN	-102	///< 设备未打开
#define SRIO_ERR_BUF_OVERFLOW	-103	///< 数据超长
#define SRIO_ERR_DEV_OPEN   	-104	///< 设备打开遇到错误
#define SRIO_ERR_BAR_MAP    	-105	///< Bar MAP失败
#define SRIO_ERR_PCI_CFG    	-106	///< 读取PCI配置信息失败
#define SRIO_ERR_CH_CNT      	-107	///< 读取通道数量错误
#define SRIO_ERR_CH_NOTFOUND   	-108	///< 该硬件上不存在对应通道
#define SRIO_ERR_DEV_HANDLE     -109	///< 错误的设备句柄
#define SRIO_ERR_LOG         	-110	///< 创建LOG文件失败
#define SRIO_ERR_FILE_OPEN    	-111	///< 打开文件失败
#define SRIO_ERR_FILE_LENGTH  	-112	///< 文件长度错误
#define SRIO_ERR_VERI_FAILED  	-113	///< 校验失败
#define SRIO_ERR_DMA_FAIL		-120	///< 系统内核空间申请失败
#define SRIO_ERR_DMA_MAP		-121	///< 系统内核空间映射失败
#define SRIO_ERR_CLK_CFG    	-122	///< 时钟配置错误
#define SRIO_ERR_SYSTEM      	-123	///< 系统错误
#define SRIO_ERR_DEVBUSY      	-124	///< 设备已经被其他程序占用。
#define SRIO_ERR_RESP_TIMEOUT   -125	///< 响应超时。
#define SRIO_ERR_HOST_LOCK      -126	///< 设备已经被HOST锁定。
#define SRIO_ERR_DEV_INVALID    -127    ///< 硬件检查失败
#define SRIO_ERR_GTY_UNLOCK     -128    ///< GTY未锁定
#define SRIO_ERR_TX_FAIL		-129    ///< 发送数据失败
#define SRIO_ERR_MON_UNINIT		-130	///< 监控功能未初始化
#define SRIO_ERR_MMAP_SIZE		-140	///< 映射空间超出最大空间长度
#define SRIO_ERR_WIN_UNINIT		-151	///< 所调用窗口未初始化
#define SRIO_ERR_WIN_OVERFLOW	-152	///< 访问空间超出窗口范围
#define SRIO_ERR_WIN_BUSY    	-153	///< 窗口被其他事务占用，申请占用失败
#define SRIO_ERR_DID_LOCK    	-180	///< SRIO ID 已经被权限更高的HOST锁定

#define SRIO_ERR_WAIT_TIMEOUT 	-190	///< 等待超时
#define SRIO_ERR_UNDEFINE    	-200	///< 未定义错误

// 警告代码

/*******************************SRIO 设备信息**********************************/
// 枚举设备信息
typedef struct _SRIO_DEVINFO
{
	UINT32 typeCode;		///< 设备类型代码(保留)
	UINT32 chNum;           ///< 设备包含的通道数量
}SRIO_DEVINFO, *PSRIO_DEVINFO;
//监控方向定义
enum
{
	Transmit = 0,
	Receive = 1
};
//条件定义
enum
{
	filter = 0,
	trigger = 1
};

//数据类型定义
enum
{
	doorbell = 0,
	pass_through = 1,
	nread = 2,
	target_nw = 3,
	target_nwresp = 4,
	target_sw = 5,
	target_message = 6,
	target_datastream = 7,
	direct_mom_send = 8,
	direct_mom_recv = 9,
	spectrum_mom = 10
};

/******************************SRIO 监控包格式*********************************/
// FTYPE
#define FTYPE_NREAD              (0x2)	 ///< Format Type for NRead & ATOMIC
#define FTYPE_NWRITE             (0x5)	 ///< Format Type for NWrite NWrite_R ATOMIC
#define FTYPE_SWRITE             (0x6)   ///< Format Type for SWrite
#define FTYPE_MAINT              (0x8)   ///< Format Type for Maintenance
#define FTYPE_DATASTREAM         (0x9)   ///< Format Type for DataStream
#define FTYPE_DB                 (0xA)   ///< Format Type for Doorbell
#define FTYPE_MSG                (0xB)   ///< Format Type for Message
#define FTYPE_RESP               (0xD)   ///< Format Type for Response

// NREAD类TType
#define TTYPE_NREAD              (0x4)   ///< Nread
#define TTYPE_ATOMIC_INC         (0xC)   ///< 原子操作，读取再加1.支持1、2、4字节长度,地址必须对齐
#define TTYPE_ATOMIC_DEC         (0xD)   ///< 原子操作，读取再减1.支持1、2、4字节长度,地址必须对齐
#define TTYPE_ATOMIC_SET         (0xE)   ///< 原子操作，读取再置1.支持1、2、4字节长度,地址必须对齐
#define TTYPE_ATOMIC_CLR         (0xF)   ///< 原子操作，读取再置0.支持1、2、4字节长度,地址必须对齐

// NWRITE类TType
#define TTYPE_NWRITE             (0x4)   ///< Nwrite
#define TTYPE_NWRITE_R           (0x5)   ///< Nwrite_R
#define TTYPE_ATOMIC_SWAP        (0xC)   ///< 原子操作，读取再将传递的数据写入，支持1、2、4字节长度,地址必须对齐。
#define TTYPE_ATOMIC_COMP        (0xD)   ///< 原子操作，如果前8字节与原值相等则用后8字节替换原值。长度必须为16字节，地址必须对齐。
#define TTYPE_ATOMIC_TEST        (0xE)   ///< 原子操作，读取原始数据，如果数据为0，则将传递的数据写入。支持1、2、4字节长度,地址必须对齐

// RESP类TTYPE
#define TTYPE_RESP               (0x0)   ///< 无数据响应包
#define TTYPE_RESP_DATA          (0x8)   ///< 有数据响应包
#define TTYPE_RESP_MSG           (0x1)   ///< 消息包响应

// MAINTENANCE 类TTYPE
#define TTYPE_MAINT_READ_REQ     (0x0)   ///< 维护读请求
#define TTYPE_MAINT_WRITE_REQ    (0x1)   ///< 维护写请求
#define TTYPE_MAINT_READ_RESP    (0x2)   ///< 维护读响应
#define TTYPE_MAINT_WRITE_RESP   (0x3)   ///< 维护写响应
#define TTYPE_MAINT_PORT_WRITE   (0x4)   ///< 维护端口写

// 响应状态
#define STATUS_DONE              (0x0)   ///< 请求成功完成
#define STATUS_ERROR             (0x7)   ///< 错误

// Set/Get Option Code
/*!
    OPTION_TIME_MODE
	时间戳模式设置，可以将模式设置为本地时间、B码格林威治时间、
	B码北京时间、计数器。
	默认情况下使用的是本地时间，B码时间需要硬件有B码信号接入。
	option value 为UINT32类型，可能的值如下
		0：本地时间（默认值）
		1：B码格林威治时间
		2：B码北京时间
		3：计数器
	Get Option函数读取当前时间模式的时候param参数未使用。
*/
#define OPTION_TIME_MODE        0x40000001U 

/*!
	OPTION_TRESP_SOFT
	Target端响应模式设置，可以设置为硬件响应或者软件响应。
	option value 为UINT32类型，可能的值如下
		0：硬件响应（默认值）
		1：软件响应
	Get Option函数读取当响应模式的时候param参数未使用。
*/
#define OPTION_TRESP_SOFT        0x40000002U ///< Target端响应模式设置

/*!
	OPTION_IRESP_WAIT
	HOST端部分请求，Target端会有响应包回来。对于带数据的响应包，HOST端必须等待。
	对于不带数据的响应包，HOST端可以选择等待或者不等待。不等待的时候可以通过读取
	OPTION_WORK_STATUS操作判断是否有未响应或者错误响应的请求。
	option value 为UINT32类型，可能的值如下
		0：不等待不带数据的响应包（默认值）
		1：等待不带数据的响应包
	Get Option函数读取当的时候param参数未使用。
*/
#define OPTION_IRESP_WAIT        0x40000003U 



// Get Option Code
#define OPTION_STAT_RECV        0x80000001U ///< 通信接收统计,param参数为id,返回SRIO_STATS类型结构统计信息。
#define OPTION_STAT_SEND        0x80000002U ///< 通信发送统计,param参数为id,返回SRIO_STATS类型结构统计信息。
#define OPTION_STAT_SPECT       0x80000003U ///< 分光接收统计,param参数为id,返回SRIO_STATS类型结构统计信息。

/*!
	OPTION_WORK_STATUS
	板卡工作状态查看, 查看IREQ响应包数量是否正常，是否存在错误响应。
	option value 为SRIO_WORK_STATUS类型
	Get Option函数param参数未使用。
*/
#define OPTION_WORK_STATUS      0x80000004U

// ftype在包头中的位置
typedef struct _HEADER_COM
{
	UINT64       : 32;
	UINT64       : 12;
	UINT64 crf   : 1;
	UINT64 prio  : 2;
	UINT64       : 1;
	UINT64 ttype : 4;
	UINT64 ftype : 4;
	UINT64       : 8;
}HEADER_COM, *pHEADER_COM;

// IO包包头 包括原子操作
typedef struct _HEADER_NREAD_NWRITE
{
	UINT64 addr  : 34;	// 地址低32位
	UINT64       : 2;
	UINT64 size  : 8;	// 负载数据长度减一
	UINT64 crf   : 1;
	UINT64 prio  : 2;
	UINT64       : 1;
	UINT64 ttype : 4;
	UINT64 ftype : 4;
	UINT64 srctid: 8;
}   HEADER_NREAD, *pHEADER_NREAD,
	HEADER_NWRITE, *pHEADER_NWRITE;

// 流写包头
typedef struct _HEADER_SWRITE
{
	UINT64 addr  : 34;	// 地址低32位
	UINT64       : 2;
	UINT64 size  : 8;	// 负载数据长度减一
	UINT64 crf   : 1;
	UINT64 prio  : 2;
	UINT64       : 5;
	UINT64 ftype : 4;
	UINT64       : 8;
}HEADER_SWRITE, *pHEADER_SWRITE;

// 门铃包头
typedef struct _HEADER_DB
{
	UINT64         : 16;
	UINT64 info    : 16;
	UINT64         : 12;
	UINT64 crf     : 1;
	UINT64 prio    : 2;
	UINT64         : 5;
	UINT64 ftype   : 4;
	UINT64 srctid  : 8;
}HEADER_DB, *pHEADER_DB;

// 消息包包头
typedef struct _HEADER_MSG
{
	UINT64 ltr     : 2;
	UINT64         : 2;
	UINT64 mailbox : 6;
	UINT64         : 22;
	UINT64         : 4;
	UINT64 size    : 8;	// 负载数据长度减一
	UINT64 crf     : 1;
	UINT64 prio    : 2;
	UINT64         : 5;
	UINT64 ftype   : 4;
	UINT64 msgseg  : 4;
	UINT64 msglen  : 4;

}HEADER_MSG, *pHEADER_MSG;

// 响应包包头
typedef struct _HEADER_RESP
{
	UINT64         : 32;
	UINT64         : 3;
	UINT64 e       : 1;
	UINT64         : 8;
	UINT64 crf     : 1;
	UINT64 prio    : 2;
	UINT64         : 1;
	UINT64 ttype   : 4;
	UINT64 ftype   : 4;
	UINT64 taginfo : 8;
}HEADER_RESP, *pHEADER_RESP;

// 数据流包头
#define DS_SERXOP_START		0x80	///< 数据流起始包
#define DS_SERXOP_END		0x40	///< 数据流结束包
#define DS_SERXOP_XH		0x04	///< 扩展头
#define DS_SERXOP_ODD		0x02	///< 计数半字
#define DS_SERXOP_PAD		0x01	///< 有填充字节补齐半字边界

typedef struct _HEADER_DATASTREAM
{
	UINT64 len      : 16;
	UINT64 streamID : 16;
	UINT64          : 4;
	UINT64 cos      : 8;
	UINT64 crf      : 1;
	UINT64 prio     : 2;
	UINT64          : 5;
	UINT64 ftype    : 4;
	UINT64 SERxOP   : 8;
}HEADER_DATASTREAM, *pHEADER_DATASTREAM;

// SRIO 包头
typedef union _SRIO_HEADER
{
	HEADER_COM			com;
	HEADER_NREAD		nread;
	HEADER_NWRITE		nwrite;
	HEADER_SWRITE		swrite;
	HEADER_DB			doorbell;
	HEADER_MSG			msg;
	HEADER_RESP			resp;
	HEADER_DATASTREAM	datastream;
	ULARGE_INTEGER      value;          
}SRIO_HEADER, *PSRIO_HEADER;

// 时间标识
// 时分秒时间戳{ms,ms,ms,us,us,us,ns(8b)}{0x00,HH-MM-SS}
typedef union _SRIO_TIMETAG
{
	struct {
		UINT64 sec : 8;   ////< 秒，2位BCD码
		UINT64 min : 8;   ////< 分，2位BCD码
		UINT64 hour : 8;  ////< 时，2位BCD码
		UINT64 rsv : 8;   ////< 保留
		UINT64 ns : 8;    ////< tick，占据8 bit，单位为4ns。
		UINT64 us : 12;   ////< 微秒，3位BCD码
		UINT64 ms : 12;   ////< 毫秒，3位BCD码
	};
	UINT64 tick;          ////< 当时间模式为计数器时，计数器值，4ns为单位
}SRIO_TIMETAG;

// 监控包
typedef struct _SRIO_MON_PKT
{
	UINT32       seqnum;		///< 包序号
	UINT32       gap;		    ///< 与前一包的间隔时长，单位us
	UINT32       dir;		    ///监控方向，Transmit/Receive
	SRIO_TIMETAG timetag;		///< 时间戳
	UINT16       len;			///< 负载数据字节长度8字节的整数倍
	UINT16       dstid;			///< 目的ID
	UINT16       srcid;			///< 源ID
	SRIO_HEADER  hd;		    ///< SRIO包头
	UINT8        data[256+8];		///< 负载数据
}SRIO_MON_PKT, *PSRIO_MON_PKT;

/*********************************SRIO 统计信息************************************/
// 统计信息
typedef struct _SRIO_STATS
{
	UINT64  totalByteCnt;         ///< 总字节数
	UINT64  totalPacketCnt;		  ///< 总包数
	UINT64  FtypeByteCnt[16];     ///< 每种Ftype字节数
	UINT64  FtypePacketCnt[16];	  ///< 每种Ftype包数
}SRIO_STATS, *PSRIO_STATS;

typedef struct _SRIO_WORK_STATUS
{
	//硬件接收计数
	UINT32  hwSpectRecvCnt;  ///< 硬件分光监控接收计数
	UINT32  hwSpectDropCnt;  ///< 硬件分光监控丢包计数
	UINT32  hwMonRxCnt;		///< 硬件直连监控接收计数
	UINT32  hwMonRxDropCnt;  ///< 硬件直连监控接收丢包计数
	UINT32  hwMonTxCnt;		///< 硬件直连监控发送计数
	UINT32  hwMonTxDropCnt;  ///< 硬件直连监控发送丢包计数
	UINT32  hwDbRecvCnt;   ///< 硬件Doorbell接收计数
	UINT32  hwNrRecvCnt;   ///< 硬件Nread接收计数
	UINT32  hwNwRecvCnt;   ///< 硬件Nwrite接收计数
	UINT32  hwNwrRecvCnt;   ///< 硬件Nwrite_R接收计数
	UINT32  hwSwRecvCnt;   ///< 硬件Swrite接收计数
	UINT32  hwMgRecvCnt;   ///< 硬件Message接收计数
	UINT32  hwDsRecvCnt;   ///< 硬件Datastream接收计数
	UINT32  hwDbRespCnt;   ///< 硬件Doorbell 回复包计数
	UINT32  hwMgRespCnt;   ///< 硬件Message 回复包计数
	UINT32  hwNrRespCnt;   ///< 硬件Nread 回复包计数
	//软件接收计数
	UINT32  softDbRecvCnt;   ///< 软件Doorbell接收计数
	UINT32  softNrRecvCnt;   ///< 软件Nread接收计数
	UINT32  softNWRecvCnt;   ///< 软件Nwrite接收计数
	UINT32  softNwrRecvCnt;   ///< 软件NwriteR接收计数
	UINT32  softSWRecvCnt;   ///< 软件Swrite接收计数
	UINT32  softMgRecvCnt;   ///< 软件Message接收计数
	UINT32  softDsRecvCnt;   ///< 软件Datastream接收计数
	UINT32  softMonTxCnt;		///< 软件直连监控发送计数
	UINT32  softMonRxCnt;	///< 软件直连监控接收计数
	UINT32  softSpectvCnt;
	//软件丢包计数
	UINT32  softDbDropCnt;   ///< 软件Doorbell丢包计数
	UINT32  softNrDropCnt;	 ///< 软件Nread丢包计数
	UINT32  softNwDropCnt;	 ///< 软件Nwritee丢包计数
	UINT32  softNwrDropCnt;	 ///< 软件Nwritee丢包计数
	UINT32  softSwDropCnt;	 ///< 软件Nwritee丢包计数
	UINT32  softMgDropCnt;	 ///< 软件Message丢包计数
	UINT32  softDsDropCnt;	 ///< 软件Datastream丢包计数
	UINT32  softMonRxDropCnt; ///< 软件直连监控接收丢包计数
	UINT32  softMonTxDropCnt;	///< 软件直连监控发送丢包计数
	UINT32  softSpectvDropCnt;
	//软件发送计数
	UINT32  softDbSendCnt;
	UINT32  softNrSendCnt;
	UINT32  softNwSendCnt;
	UINT32  softNwrSendCnt;
	UINT32  softSwSendCnt;
	UINT32  softMgSendCnt;
	UINT32  softDsSendCnt;
	UINT32  unknownTypeDropCnt;  ///< 未知类型丢包计数

	//带宽统计
	UINT32	TXMaxBW;		//TX最大带宽
	UINT32	RXMaxBW;		//RX最大带宽
	//DDR 状态
	UINT32  DDR0_Status;
	UINT32  DDR1_Status;
}SRIO_WORK_STATUS, *PSRIO_WORK_STATUS;

typedef struct _SRIO_BW_STATUS
{
	UINT32  TX_Curr_BW;
	UINT32  TX_Max_BW;
	UINT32  RX_Curr_BW;
	UINT32  RX_Max_BW;
}SRIO_BW_STATUS, *PSRIO_BW_STATUS;

/*********************************SRIO 监控过滤************************************/
// 过滤使能控制定义

typedef struct _SRIO_MON_CONDITION
{
	UINT16           srcIdMask;    ///< 过滤的源ID
	UINT16           srcIdValue;   ///< 过滤的源ID
	UINT16           destIdMask;   ///< 过滤的目的ID
	UINT16           destIdValue;  ///< 过滤的目的ID
	SRIO_HEADER      headerMask;   ///< 过滤的Hello 包头
	SRIO_HEADER      headerValue;  ///< 过滤的Hello 包头
}SRIO_MON_CONDITION, *PSRIO_MON_CONDITION;


/******************************* SRIO 监控模式 ******************************/

#define     MON_MODE_NORMAL        (UINT32)(0x00000000)  ///< 正常监控
#define     MON_MODE_FILTER        (UINT32)(0x00000001)  ///< 过滤监控
#define     MON_MODE_TRIG_S        (UINT32)(0x00000002)  ///< 单次触发监控
#define     MON_MODE_TRIG_C        (UINT32)(0x00000003)  ///< 多次触发监控

/******************************* SRIO 分光监控 ******************************/

#define SPECT_ACKID(frame)              ((frame)[0]>>2)
#define SPECT_PRIO(frame)               ((frame)[1]>>6)
#define SPECT_TT(frame)                 (((frame)[1]>>4)&0x3)
#define SPECT_FTYPE(frame)              (((frame)[1]>>0)&0xF)
#define SPECT_DSTID(frame)              (SPECT_TT(frame)?((((UINT16)((frame)[2]))<<8)|((frame)[3])): ((frame)[2]))
#define SPECT_SRCID(frame)              (SPECT_TT(frame)?((((UINT16)((frame)[4]))<<8)|((frame)[5])): ((frame)[3]))

#define SPECT_NWRITE_TTYPE(frame)       (SPECT_TT(frame)?((frame)[6]>>4): ((frame)[4]>>4))
#define SPECT_NWRITE_WRSIZE(frame)      (SPECT_TT(frame)?((frame)[6]&0xF): ((frame)[4]&0xF))
#define SPECT_NWRITE_TID(frame)         (SPECT_TT(frame)?((frame)[7]): ((frame)[5]))
#define SPECT_NWRITE_ADDR_32(frame)     (htonl(*((PUINT32)((frame)+(SPECT_TT(frame)?8:6))))&0xFFFFFFF8)
#define SPECT_NWRITE_WPTR_32(frame)     ((htonl(*((PUINT32)((frame)+(SPECT_TT(frame)?8:6))))>>2)&0x1)
#define SPECT_NWRITE_XAMSBS_32(frame)   (htonl(*((PUINT32)((frame)+(SPECT_TT(frame)?8:6))))&0x3)
#define SPECT_NWRITE_DATA_OFFSET(frame) (SPECT_TT(frame)?12:10)

#define SPECT_NREAD_TTYPE(frame)        SPECT_NWRITE_TTYPE(frame)    
#define SPECT_NREAD_WRSIZE(frame)       SPECT_NWRITE_WRSIZE(frame)   
#define SPECT_NREAD_TID(frame)          SPECT_NWRITE_TID(frame)      
#define SPECT_NREAD_ADDR_32(frame)      SPECT_NWRITE_ADDR_32(frame)  
#define SPECT_NREAD_WPTR_32(frame)      SPECT_NWRITE_WPTR_32(frame)  
#define SPECT_NREAD_XAMSBS_32(frame)    SPECT_NWRITE_XAMSBS_32(frame)
  
#define SPECT_SWRITE_ADDR_32(frame)     (htonl(*((PUINT32)((frame)+(SPECT_TT(frame)?6:4))))&0xFFFFFFF8)
#define SPECT_SWRITE_XAMSBS_32(frame)   (htonl(*((PUINT32)((frame)+(SPECT_TT(frame)?6:4))))&0x3)
#define SPECT_SWRITE_DATA_OFFSET(frame) (SPECT_TT(frame)?10:8)

#define SPECT_MAINT_TTYPE(frame)        SPECT_NWRITE_TTYPE(frame)    
#define SPECT_MAINT_WRSIZE(frame)       SPECT_NWRITE_WRSIZE(frame)   
#define SPECT_MAINT_TID(frame)          SPECT_NWRITE_TID(frame)   
#define SPECT_MAINT_HOPCNT(frame)       (SPECT_NWRITE_ADDR_32(frame)>>24)  
#define SPECT_MAINT_OFFSET(frame)       ((SPECT_NWRITE_ADDR_32(frame)>>3)&0x1FFFFF)  
#define SPECT_MAINT_WPTR(frame)         SPECT_NWRITE_WPTR_32(frame)
#define SPECT_MAINT_DATA_OFFSET(frame) (SPECT_TT(frame)?12:10)

#define SPECT_RESP_TTYPE(frame)         SPECT_NWRITE_TTYPE(frame)    
#define SPECT_RESP_STATUS(frame)        SPECT_NWRITE_WRSIZE(frame)   
#define SPECT_RESP_TID(frame)           SPECT_NWRITE_TID(frame) 
#define SPECT_RESP_DATA_OFFSET(frame)   (SPECT_TT(frame)?8:6)

#define SPECT_DOORBELL_TID(frame)       SPECT_NWRITE_TID(frame) 
#define SPECT_DOORBELL_MSB(frame)       (SPECT_TT(frame)?((frame)[8]): ((frame)[6]))
#define SPECT_DOORBELL_LSB(frame)       (SPECT_TT(frame)?((frame)[9]): ((frame)[7]))
									    
#define SPECT_MSG_LEN(frame)            SPECT_NWRITE_TTYPE(frame)    
#define SPECT_MSG_SSIZE(frame)          SPECT_NWRITE_WRSIZE(frame)   
#define SPECT_MSG_LTR(frame)            (SPECT_NWRITE_TID(frame)>>6)  
#define SPECT_MSG_MBOX(frame)           ((SPECT_NWRITE_TID(frame)>>4)&0x2)  
#define SPECT_MSG_SEG(frame)            (SPECT_NWRITE_TID(frame)&0xF)  
#define SPECT_MSG_DATA_OFFSET(frame)    (SPECT_TT(frame)?8:6)


typedef struct _SRIO_RX_TIMETAG
{
	UINT32 cnt : 8;		 ///<
	UINT32 us : 12;		///< BCD码
	UINT32 ms : 12;		///< BCD码
	UINT8 sec;			///< HEX编码 
	UINT8 min;			///< HEX编码
	UINT8 hour;       ///< HEX编码
	UINT8 rsv0;       ///< 
	UINT8 date;			///< 
	UINT8 mon;        ///<  
	UINT8 year;       ///< 年份的最后两位
	UINT8 rsv1;       ///< 
}SRIO_RX_TIMETAG, *PSRIO_RX_TIMETAG;

typedef struct _SRIO_SPECT_PKT
{
	UINT32       seqNum;
	UINT32       len;        ///< frame段字节长度
	SRIO_TIMETAG timetag;
	UINT8        frame[320];
}SRIO_SPECT_PKT, *PSRIO_SPECT_PKT;

typedef struct _SRIO_SPECT_CONDITION
{
	UINT8 mask[20];
	UINT8 value[20];
}SRIO_SPECT_CONDITION, *PSRIO_SPECT_CONDITION;

#define SPECT_MODE_NORMAL     0 ///< 分光监控，普通监控模式
#define SPECT_MODE_FILTER     1 ///< 分光监控，过滤模式
#define SPECT_MODE_TRIG_S     2 ///< 分光监控，单次触发模式
#define SPECT_MODE_TRIG_C     3 ///< 分光监控，持续触发模式

/*******************************SRIO 链路状态**********************************/
typedef struct _SRIO_PORT_INFO
{
	UINT32 linkStatus;   ///< 1: Link ok           0: Link failed
	UINT32 laneWidth ;   ///< 0: x1                1: x2         2: x4
	UINT32 portError ;   ///< 1: Error             0: No Error
	UINT32 portStatus;   ///< 1: ok                0: failed
	UINT32 negWidth;     ///< 1: x1                0: 协商宽度不为x1         
	UINT32 rateAdjust;   ///< 1: 可调速率固件      0: 不可调速率固件
	                     ///< 可调速率固件可以调用SetRate函数更改线速率
}SRIO_PORT_INFO, *PSRIO_PORT_INFO;

/*******************************SRIO 硬件版本**********************************/
typedef struct _SRIO_VERSION
{
	UINT32 verFPGA;
	char   buildFPGA[20];
	UINT32 verAPI;
	char   buildAPI[20];
}SRIO_VERSION, *PSRIO_VERSION;

/********************************** CTRL 信息 **********************************/
// 发送门铃、Nread、Nwrite、Swrite通过Ctrl设置类型和优先级
#define CTRL_SET_TTYPE(n)   (((n)&0xF)<<0)
#define CTRL_SET_PRIO(n)    (((n)&0x3)<<4)
#define CTRL_SET_CRF(n)     (((n)&0x1)<<6)

#define CTRL_GET_TTYPE(n)   (((n)>>0)&0xF)
#define CTRL_GET_PRIO(n)    (((n)>>4)&0x3)
#define CTRL_GET_CRF(n)     (((n)>>6)&0x1)

/**********************************SRIO 门铃***********************************/
typedef struct _SRIO_DB_INFO
{
	UINT8   ftype;
	UINT8   ttype;
	UINT8   crf;        ///< Critical request flow, 0或者1
	UINT8   prio;       ///< 优先级 (0~2)
	UINT16  info;       ///< 门铃信息
}SRIO_DB_INFO, *PSRIO_DB_INFO;

/**********************************SRIO IO***********************************/
typedef struct _SRIO_IO_INFO
{
	UINT8   crf;        ///< Critical request flow, 0或者1
	UINT8   prio;       ///< 优先级 (0~2)
	UINT8   ftype;      ///< IO操作的FTYPE
	UINT8   ttype;      ///< IO操作的TTYPE
	UINT64  addr;       ///< SRIO起始地址
}SRIO_IO_INFO, *PSRIO_IO_INFO;

/**********************************SRIO 消息***********************************/
typedef struct _SRIO_MSG_INFO
{
	UINT8   crf;        ///< Critical request flow, 0或者1
	UINT8   prio;       ///< 优先级 (0~2)
	UINT8   ftype;
	UINT8   ttype;
	UINT16  mbox;       ///< 邮箱
	UINT16  letter;     ///< 信件号
	UINT16  retry;      ///< 消息重试次数
}SRIO_MSG_INFO, *PSRIO_MSG_INFO;

/**********************************SRIO 数据流*********************************/

typedef struct _SRIO_DS_INFO
{
	UINT8   ftype;
	UINT8   ttype;
	UINT8	crf;     ///< Critical request flow
	UINT8	prio;    ///< 优先级，取值范围0~3
	UINT8	cos;     ///< Class of Service 服务类型
	UINT16	stream;  ///< Stream id
}SRIO_DS_INFO, *PSRIO_DS_INFO;

/**********************************SRIO 自测试*********************************/
typedef struct _BIT_INFO
{
	double temperature;
	double vccint;
	double vccaux;
	double vccbram;
}SRIO_BIT_INFO, *PSRIO_BIT_INFO;

typedef struct _DATA_INFO
{
	UINT16	Data_Type;	
	UINT32	SeqNo;
	union 
	{
		SRIO_MSG_INFO	Msg_info;
		SRIO_IO_INFO	IO_info;
		SRIO_DB_INFO	Db_info;
		SRIO_DS_INFO	Ds_info;
	}union_data;
	SRIO_RX_TIMETAG	TimeTag;
}SRIO_DATA_INFO, *PSRIO_DATA_INFO;

/*******************************SRIO 配置空间地址******************************/
/**
 *  Capability Address Register Space 0x00-0x3C Registers
 */
#define CAR_DEV_IDENTITY             0x00000000     /**< Device Identity CAR */
#define CAR_DEV_INFOR                0x00000004     /**< Device Information CAR */
#define CAR_ASM_IDENTITY             0x00000008     /**< Assembly Identity CAR */
#define CAR_ASM_INFOR                0x0000000C     /**< Assembly Information CAR */
#define CAR_ELE_FEATURES             0x00000010     /**< Processing Element Features CAR */
#define CAR_SWP_INFO                 0x00000014     /**< Switch Port Information CAR */
#define CAR_SRC_OPS                  0x00000018     /**< Source operations CAR */
#define CAR_DST_OPS                  0x0000001C     /**< Destination operations CAR */

/**
*  Command and Status Register Space 0x040-0xFC Registers
*/
#define CSR_PELL_CTRL                0x0000004C     /**< PE Logical layer Control CSR */
#define CSR_LCS0_BASEADDR            0x00000058     /**< Local Configuration Space 0 Base Address CSR */
#define CSR_LCS1_BASEADDR            0x0000005C     /**< ocal Configuration Space 1 Base Address CSR */
#define CSR_BASE_DID                 0x00000060     /**< Base Device ID CSR */
#define CSR_HOST_DID                 0x00000068     /**< Host Base Device ID Lock CSR */
#define CSR_COMPONENT_TAG            0x0000006C     /**< Component Tag CSR */

/**
 *  Extended Feature Register Space 0x0100-0xFFFC Registers
 */
#define EFR_LP_SERIAL_HEADER         0x00000100     /**< Extended features LP Serial Register Block Header */
#define EFR_PORT_LINK_TOUT           0x00000120     /**< Port Link Timeout CSR */
#define EFR_PORT_RESP_TOUT           0x00000124     /**< Port Response Timeout CSR */
#define EFR_PORT_GEN_CTL             0x0000013C     /**< General Control CSR */
#define EFR_PORT_N_MNT_REQ           0x00000140     /**< Port n Link Maintenance Request CSR */
#define EFR_PORT_N_MNT_RES           0x00000144     /**< Port n Maintenance Response CSR */
#define EFR_PORT_N_ACKID             0x00000148     /**< Port n Local Ack ID CSR */
#define EFR_PORT_N_ERR_STS           0x00000158     /**< Port n Error and Status CSR */
#define EFR_PORT_N_CTL               0x0000015C     /**< Port n Control CSR */
#define EFR_LP_SERIAL_LAN            0x00000400     /**< LP-Serial Lane Extended Features offset */
#define EFR_SL_HEADER                0x00000000     /**< Serial Lane Block Header */
#define EFR_SLS0_CSR(n)              (0x10 + n*0x20)/**< Serial Lane N Status 0 CSR */
#define EFR_SLS1_CSR(n)              (0x14 + n*0x20)/**< Serial Lane N Status 1 CSR */

 /**
  * Implementation Defined Space 0x010000 - 0xFFFFFC Registers
  */
#define IMP_WCSR_OFFSET           0x10000  /**< Water Mark CSR */
#define IMP_BCSR_OFFSET		      0x10004  /**< Buffer Control CSR */
#define IMP_MRIR_OFFSET 		  0x10100  /**< Maintenance Request Information Register. */

/******************************* Target 回调函数设置 ******************************/
#define TARGET_CALLBACK_IO           0x10000000U   ///< 设置Nread、Nwrite、Nwrite_R、Swrite回调函数
#define TARGET_CALLBACK_DOORBELL     0x20000000U   ///< 设置Doorbell回调函数
//typedef UINT32(_stdcall *SRIO_CALLBACK)(HANDLE hDev, UINT16 srcid, UINT16 dstid, PVOID param, UINT32 len, PUINT8 data);
typedef UINT32(_stdcall *SRIO_CALLBACK)(HANDLE hDev, PUINT16 srcid, PUINT16 dstid,PVOID param, UINT32 len, PUINT8 data);
typedef UINT32(_stdcall *SRIO_MonCALLBACK)(HANDLE hDev, UINT32 len, PSRIO_MON_PKT data);
#ifdef __cplusplus
	extern "C" {
#endif

	/*************************** SRIO通用控制函数 ******************************/


	/**
	* WTAPI_SRIO_DeviceEnum()
	*
	* 枚举设备.
	*
	* Arguments:
	*  pDevInfo   - 可选参数，设备信息存储空间，空间长度必须大于
	*      SRIO_MAX_DEV*sizeof(SRIO_DEVINFO)。可以传递NULL。
	*
	* Return Value:
	*  设备数量.
	*/
	API_EXPORT  UINT32 FUNC_CALL WTAPI_SRIO_DeviceEnum(
		PSRIO_DEVINFO     pDevInfo
		);

	/**
	* WTAPI_SRIO_OpenChannel()
	*
	* 打卡设备.
	*
	* Arguments:
	*  instance - 第几个设备(0-7)
	*  channel  - 第几个通道(0-1)
	*  pHandle  - 返回设备控制句柄
	*
	* Return Value:
	*  成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_OpenChannel(
		UINT32             instance,
		UINT32             channel,
		PHANDLE            pHandle
	);

	/**
	* WTAPI_SRIO_CloseChannel()
	*
	* 关闭设备.
	*
	* Arguments:
	*	hDev - 设备控制句柄
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_CloseChannel(
		HANDLE            hDev
		);

	/**
	* WTAPI_SRIO_ResetChannel()
	*
	* 硬件复位.
	*
	* Arguments:
	*	hDev - 设备控制句柄
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_ResetChannel(
		HANDLE            hDev
		);
	/*
	* WTAPI_SRIO_SetSoftEn()
	*
	* SRIO透传使能.
	*
	* Arguments:
	*	hDev		- 设备控制句柄
	*	Option		- 发送or接收
	*	En			- 使能or不使能
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetSoftEn
		(
			HANDLE            hDev,
			UINT32			  Option,
			UINT32			  En
			);

	/*
	* WTAPI_SRIO_SetRspEn()
	*
	* SRIO软件回复包使能.
	*
	* Arguments:
	*	hDev		- 设备控制句柄
	*	En			- 使能or不使能
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetRspEn
		(
			HANDLE            hDev,
			UINT32			  En
			);

	/*
	* WTAPI_SRIO_SetRxEn()
	*
	* SRIO通信接收使能.
	*
	* Arguments:
	*	hDev		- 设备控制句柄
	*	En			- 使能or不使能
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetRxEn
		(
			HANDLE            hDev,
			UINT32			  En
			);


	/**
	* WTAPI_SRIO_SetLocalID()
	*
	* 设置SRIO总线本地ID.
	*
	* Arguments:
	*	hDev - 设备控制句柄
	*	id   - SRIO总线ID值
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetLocalID (
		HANDLE            hDev,
		UINT16            id
		);

	/**
	* WTAPI_SRIO_GetLocalID()
	*
	* 获取SRIO总线本地ID.
	*
	* Arguments:
	*	hDev - 设备控制句柄
	*	pID  - 返回SRIO总线ID
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_GetLocalID(
		HANDLE            hDev,
		PUINT16           pID
		);

	/**
	* WTAPI_SRIO_GetPortStatus()
	*
	* 获取SRIO总线链路状态.
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*	pPortInfo  - SRIO端口链路状态
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_GetPortStatus(
		HANDLE             hDev,
		PSRIO_PORT_INFO    pPortInfo
		);

	/**
	* WTAPI_SRIO_SetRate()
	*
	* 设置SRIO总线通道速率.
	*
	* Arguments:
	*	hDev - 设备控制句柄
	*	rate - SRIO总线速率
	*        - 1:线速率1.25G
	*        - 2:线速率2.5G
	*        - 3:线速率3.125G
	*        - 5:线速率5G
	*        - 6:线速率6.25G
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetRate(
		HANDLE            hDev,
		UINT32            rate
	);

	/**
	* WTAPI_SRIO_GetRate()
	*
	*  获取SRIO总线通道速率.
	*
	* Arguments:
	*	hDev - 设备控制句柄
	*	pRate- SRIO总线速率
	*        - 1:线速率1.25G
	*        - 2:线速率2.5G
	*        - 3:线速率3.125G
	*        - 5:线速率5G
	*        - 6:线速率6.25G
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_GetRate(
		HANDLE            hDev,
		PUINT32           pRate
	);

	/**
	* WTAPI_SRIO_GetVersion()
	*
	* 获取SRIO总线链路状态.
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*	pVer       - 版本信息
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_GetVersion(
		HANDLE             hDev,
		PSRIO_VERSION      pVer
	);

	/**
	* WTAPI_SRIO_BuildInTest()
	*
	* 自测试.返回电压、温度、时钟等信息
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*	pBitInfo   - 自测试信息
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_BuildInTest(
		HANDLE             hDev,
		PSRIO_BIT_INFO     pBitInfo
	);

	/*
* WTAPI_SRIO_FirmwareUpdate()
*
* FPGA固件更新函数.
*
* Arguments:
*	instance    - 板卡序号，表示更新第几张SRIO卡的Flash，从0开始计数
*	fileName    - 固件文件名称
*	pProgress   - 固件更新进度，
*                 Progress进度值0-10000表示擦除进度
*                 Progress进度值10000-20000表示写入进度
*                 Progress进度值20000-30000表示验证进度
*
* Return Value:
*	成功或者错误类型.
*/
	API_EXPORT INT32 FUNC_CALL WTAPI_SRIO_FirmwareUpdate(
		UINT32            instance,
		const wchar_t    *fileName,
		volatile UINT32  *pProgress
	);

	/**
	* WTAPI_SRIO_SetOption()
	*
	* 信息设置
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*	option     - 操作代码
	*	           - OPTION_TIME_MODE 设置时间模式
	*	           - OPTION_TRESP_SOFT 设置响应模式
	*	optVal     - 操作数据地址
	*	valLen     - 操作数据长度
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetOption(
		HANDLE            hDev,
		UINT32            option,
		PVOID             optVal,
		UINT32            valLen
	);

	/**
	* WTAPI_SRIO_GetOption()
	*
	* 信息设置
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*	option     - 操作代码
	*	           - OPTION_COM_UP_SET 通信数据上行开关
	*	param      - 操作参数
	*	optVal     - 操作数据地址
	*	valLen     - 操作数据长度
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_GetOption(
		HANDLE            hDev,
		UINT32            option,
		UINT32            param,
		PVOID             optval,
		PUINT32           plen
	);

	/***************************** Targe 操作函数 ********************************/

	/**
	* WTAPI_SRIO_SetTargetCallback()
	*
	* 设置内存映射的中断类型及回调函数.
	*
	* Arguments:
	*	hDev         - 设备控制句柄
	*   callType     - 进入回调的事件类型设置
	*   mmapCallback - 内存映射回调函数
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetTargetCallback(
		HANDLE            hDev,
		UINT32			  callType,
		SRIO_CALLBACK     call
	);

	/**
	* WTAPI_SRIO_TargetMmapWrite()
	*
	* 设置内存映射的中断类型及回调函数.
	*
	* Arguments:
	*	hDev         - 设备控制句柄
	*   id           - TargetID
	*   addr         - 34位SRIO地址
	*   buf          - 要写入的数据缓存空间
	*   size         - 写入的数据长度
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_TargetMmapWrite(
		HANDLE            hDev,
		UINT16			  id,
		UINT64			  addr,
		PVOID             buf,
		UINT32            size
	);

	/**
	* WTAPI_SRIO_TargetMmapWrite()
	*
	* 设置内存映射的中断类型及回调函数.
	*
	* Arguments:
	*	hDev         - 设备控制句柄
	*   id           - Target id
	*   addr         - 34位SRIO地址
	*   buf          - 读取数据的缓存空间
	*   size         - 读取的数据长度
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_TargetMmapRead(
		HANDLE            hDev,
		UINT16			  id,
		UINT64			  addr,
		PVOID             buf,
		UINT32            size
	);

	/***************************** HOST 操作函数 ********************************/

	/**
	* WTAPI_SRIO_Nread()
	*
	* 使用Nread从Target读取数据
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   destID     - SRIO总线目标ID
	*   destAddr   - SRIO总线目标地址
	*   len        - 需要读取数据的长度
	*   buf        - 读取数据的缓存空间
	*   ctrl       - 设置操作类型和优先级
	*              - CTRL_SET_PRIO(prio)
	*              - CTRL_SET_CRF(crf)
	*              - CTRL_SET_TTYPE(TTYPE_ATOMIC_SET)
	*              - CTRL_SET_TTYPE(TTYPE_ATOMIC_CLEAR)
	*              - CTRL_SET_TTYPE(TTYPE_ATOMIC_INC)
	*              - CTRL_SET_TTYPE(TTYPE_ATOMIC_DEC)
	*              - CTRL_SET_TTYPE(TTYPE_NREAD)
	*	gap		   - 包间隔
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_Nread(
		HANDLE            hDev,
		UINT16			  srcid,
		UINT16			  dstid,
		UINT64			  destAddr,
		UINT32            len,
		PVOID             buf,
		UINT32            ctrl,
		UINT32            gap,
		UINT32            repeat
	);


	/**
	* WTAPI_SRIO_Nwrite()
	*
	* 发起Nwrite请求
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   destID     - SRIO总线目标ID
	*   destAddr   - SRIO总线目标地址
	*   len        - 需要发送数据的长度
	*   buf        - 发送数据的缓存空间
	*   ctrl       - 设置操作类型和优先级
	*              - CTRL_SET_PRIO(prio)
	*              - CTRL_SET_CRF(crf)
	*              - CTRL_SET_TTYPE(TTYPE_ATOMIC_TEST) 
	*              - CTRL_SET_TTYPE(TTYPE_ATOMIC_SWAP) 
	*              - CTRL_SET_TTYPE(TTYPE_ATOMIC_COMP) 
	*              - CTRL_SET_TTYPE(TTYPE_NWRITE)
	*              - CTRL_SET_TTYPE(TTYPE_NWRITE_R) 最后一包使用Nwrite_R类型
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_Nwrite(
		HANDLE            hDev,
		UINT16			  srcid,
		UINT16			  dstid,
		UINT64			  destAddr,
		UINT32            len,
		PVOID             buf,
		UINT32            ctrl,
		UINT32            gap,
		UINT32            repeat
	);

	/**
	* WTAPI_SRIO_Swrite()
	*
	* 使用SRIO流写向远端发送数据.
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   destID     - 目的ID
	*   destAddr   - SRIO总线目标地址
	*   len        - 需要发送数据的字节长度
	*   buf        - 发送数据的缓存空间，空间长度必须大于len
	*   ctrl       - 设置操作类型和优先级
	*              - CTRL_SET_PRIO(prio)
	*              - CTRL_SET_CRF(crf)
	*              - CTRL_SET_TTYPE(TTYPE_NWRITE_R) 最后一包使用Nwrite_R类型
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_Swrite(
		HANDLE            hDev,
		UINT16			  srcid,
		UINT16			  dstid,
		UINT64			  destAddr,
		UINT32            len,
		PVOID             buf,
		UINT32            ctrl,
		UINT32            gap,
		UINT32            repeat
	);

	/**
	* WTAPI_SRIO_Doorbell()
	*
	* 门铃发送.
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   srcid      - 源ID
	*   dstid      - 目的ID
	*   dbInfo     - 发送的门铃信息
	*   ctrl       - 设置优先级
	*              - CTRL_SET_PRIO(prio)
	*              - CTRL_SET_CRF(crf)
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_Doorbell(
		HANDLE            hDev,
		UINT16			  srcid,
		UINT16			  dstid,
		UINT16            dbInfo,
		UINT32            ctrl,
		UINT32            gap,
		UINT32            repeat
	);

	/**
	* WTAPI_SRIO_Message()
	*
	* 消息发送.
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   srcid      - 源ID
	*   dstid      - 目的ID
	*   msgCfg     - 发送消息信息
	*   len        - 需要发送数据的字节长度，长度需要满足(N*256)+8*(2^M)要求，N为[0,15]范围的整数，M为[0,5]范围的整数
	*   buf        - 发送数据的缓存空间，空间长度必须大于len
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_Message(
		HANDLE            hDev,
		UINT16			  srcid,
		UINT16			  dstid,
		PSRIO_MSG_INFO	  msgCfg,
		UINT32			  len,
		PVOID             buf,
		UINT32            gap,
		UINT32            repeat
	);

	/**
	* WTAPI_SRIO_DataStream()
	*
	* 使用SRIO数据流向Target端发送数据.单个数据流数据长度为1B~64KB
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   srcid      - SRIO总线源ID
	*   dstid      - SRIO总线目标ID
	*   cfg        - DataStream其他信息
	*   len        - 需要发送数据的长度
	*   buf        - 发送数据的缓存空间。
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_DataStream(
		HANDLE            hDev,
		UINT16			  srcid,
		UINT16			  dstid,
		PSRIO_DS_INFO	  cfg,
		UINT32            len,
		PVOID             buf,
		UINT32            gap,
		UINT32            repeat
		);

	/******************************SRIO 维护包*********************************/

	/**
	* WTAPI_SRIO_RegWrite()
	*
	* 配置寄存器写.
	*
	* Arguments:
	*	hDev        - 设备控制句柄
	*   regAddr     - 配置空间地址
	*   data        - 写入的数据
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_RegWrite(
		HANDLE            hDev,
		UINT32			  regAddr,
		UINT32			  data
	);

	/**
	* WTAPI_SRIO_RegRead()
	*
	* 配置寄存器读.
	*
	* Arguments:
	*	hDev        - 设备控制句柄
	*   regAddr     - 配置空间地址
	*   pData       - 获取的数据
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_RegRead(
		HANDLE            hDev,
		UINT32			  regAddr,
		PUINT32			  pData
	);

	/**
	* WTAPI_SRIO_MaintWrite()
	*
	* 维护写.
	*
	* Arguments:
	*	hDev        - 设备控制句柄
	*   destID      - 目的ID
	*   hopCnt      - 到达目标设备的HOP数
	*   offset      - 偏移
	*   data        - 写入的数据
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MaintWrite(
		HANDLE            hDev,
		UINT16			  destID,
		UINT8			  hopCnt,
		UINT32			  offset,
		UINT32			  data
	);

	/**
	* WTAPI_SRIO_MaintRead()
	*
	* 维护写.
	*
	* Arguments:
	*	hDev        - 设备控制句柄
	*   destID      - 目的ID
	*   hopCnt      - 到达目标设备的HOP数
	*   offset      - 偏移
	*   data        - 获取的数据
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MaintRead(
		HANDLE            hDev,
		UINT16			  destID,
		UINT8			  hopCnt,
		UINT32			  offset,
		PUINT32			  pData
	);

	/**
	* WTAPI_SRIO_MaintReset()
	*
	* 维护接口复位，会将配置寄存器复位.
	*
	* Arguments:
	*	hDev        - 设备控制句柄
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MaintReset(
		HANDLE            hDev
	);

	/******************************* SRIO 监控 **********************************/

	/**
	* WTAPI_SRIO_MonConditionSet()
	*
	* 设置过滤或者触发条件.条件分为4个组设置。
	* 组与组之间的条件是或关系，组内条件是与关系。
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   group      - 值的范围在0-3，表示过滤条件组号
	*   cond	   - 过滤配置信息
	*	direction  - 监控发送/接收
	*	type	   - 该组条件是触发/过滤
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonConditionSet(
		HANDLE              hDev,
		UINT32              group,
		SRIO_MON_CONDITION  cond,
		UINT32				direction,
		UINT32				type
	);

	/**
	* WTAPI_SRIO_MonConditionClear()
	*
	* 清除过滤条件。
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   group      - 值的范围在0-3，表示过滤条件组号
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonConditionClear(
		HANDLE              hDev,
		UINT32              group,
		UINT32				direction
	);

	/**
	* WTAPI_SRIO_MonConditionLogic()
	*
	* 满足Condition条件上传还是不满足Condition条件上传选择。
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   eq         - TRUE表示满足Condition条件上传，FLASE表示不满足Condition条件上传
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonConditionLogic(
		HANDLE              hDev,
		BOOL                eq,
		UINT32				dircetion
	);

	/**
	* WTAPI_SRIO_MonSetTrig()
	*
	* 设置硬件触发.
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   deep       - 触发深度配置
	*   type       - 触发类型，连续触发/单次触发
	*	direction  - 监控发送/接收
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonSetTrig(
		HANDLE              hDev,
		UINT32                deep,
		UINT32                offset,
		UINT32				  direction
	);

	/**
	* WTAPI_SRIO_MonStart()
	*
	* 开始监控.
	*
	* Arguments:
	*	hDev - 设备控制句柄
	*	type - 监控模式
	*        - MON_MODE_NORMAL
	*        - MON_MODE_FILTER
	*        - MON_MODE_TRIG_S
	*        - MON_MODE_TRIG_C
	*	direction  - 监控发送/接收
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonStart(
		HANDLE            hDev,
		UINT32            type,
		UINT32			  direction
	);

	/**
	* WTAPI_SRIO_MonStop()
	*
	* 停止监控功能.
	*
	* Arguments:
	*	hDev  - 设备控制句柄
	*	direction  - 监控发送/接收
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonStop(
		HANDLE            hDev,
		UINT32			  direction
	);

	/******************************* SRIO 分光监控 **********************************/

	/**
	* WTAPI_SRIO_SpectStart()
	*
	* 开始分光监控.
	*
	* Arguments:
	*	hDev - 设备控制句柄
	*	type - 保留参数，未使用
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectStart(
		HANDLE            hDev,
		UINT32            type
	);

	/**
	* WTAPI_SRIO_SpectStop()
	*
	* 停止分光监控功能.
	*
	* Arguments:
	*	hDev  - 设备控制句柄
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectStop(
		HANDLE            hDev
	);

	/**
	* WTAPI_SRIO_SpectReadBlock()
	*
	* 读取分光监控数据块.
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   pPktBuf    - Packet缓存数组
	*   pPktNum    - 传递入pPktBuf数组长度，返回实际读取的包个数
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectReadBlock(
		HANDLE            hDev,
		PSRIO_SPECT_PKT   pPktBuf,
		PUINT32           pPktNum
	);

	/**
	* WTAPI_SRIO_SpectMode()
	*
	* 设置分光监控模式.
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   mode       - 分光监控模式
	*   	       - SPECT_MODE_NORMAL 普通监控模式
	*   	       - SPECT_MODE_FILTER 过滤模式
	*   	       - SPECT_MODE_TRIG_S 单次触发模式
	*   	       - SPECT_MODE_TRIG_C 持续触发模式
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectMode(
		HANDLE            hDev,
		UINT32            mode
	);
	/**
	* WTAPI_SRIO_SpectFilterLogic()
	*
	* 满足Condition条件上传还是不满足Condition条件上传选择。
	*
	* Arguments:
	*	hDev       - 设备控制句柄
	*   eq         - TRUE表示满足Condition条件上传，FLASE表示不满足Condition条件上传
	*
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectFilterLogic(
		HANDLE            hDev,
		BOOL              eq
	);

	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectFilterConditionSet(
		HANDLE                hDev,
		UINT32                group,
		SRIO_SPECT_CONDITION  cond
	);

	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectFilterConditionClear(
		HANDLE                hDev,
		UINT32                group
	);

	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectTrigConditionSet(
		HANDLE                hDev,
		UINT32                group,
		SRIO_SPECT_CONDITION  cond
	);

	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectTrigConditionClear(
		HANDLE                hDev,
		UINT32                group
	);

	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectConditionSet(
		HANDLE                hDev,
		UINT32                group,
		SRIO_SPECT_CONDITION  cond,
		UINT32				  type
		);

	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectConditionClear(
		HANDLE                hDev,
		UINT32                group,
		UINT32				  type
		);

	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectTrigDeep(
		HANDLE                hDev,
		UINT32                deep
	);

	/******************************* SRIO 测试 **********************************/

	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_Test(
		HANDLE            hDev,
		UINT32			  arg0,
		UINT32			  arg1,
		UINT32			  arg2
	);

	/**
	* WTAPI_TIME_MODE_Set()
	*
	* 视频数据获取.
	*
	* Arguments:
	*	hDev		- 设备控制句柄
	*	mode		- 0 -本地RTC
	*   	        - 1 -B码格林威治
	*   	        - 2 -B码北京时间
	*   	        - 3 -计数
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  UINT32 FUNC_CALL WTAPI_TIME_MODE_Set(
		HANDLE  hDev,
		UINT32	mode
		);
	/**
	* WTAPI_TIME_MODE_Set()
	*
	* 设置监控的类型及回调函数.
	*
	* Arguments:
	*	hDev         - 设备控制句柄
	*   callType     - 进入回调的事件类型设置
	*   call - 内存映射回调函数
	* Return Value:
	*	成功或者错误类型.
	*/
	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetMonCallback(
		HANDLE            hDev,
		UINT32				type,
		SRIO_MonCALLBACK     call
		);

	API_EXPORT  double FUNC_CALL WTAPI_SRIO_GetWorkVCC(
		HANDLE            hDev
		);

	API_EXPORT  double FUNC_CALL WTAPI_SRIO_GetWorkTemp(
		HANDLE            hDev
		);

	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetBwTest(
		HANDLE            hDev
		);


	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_TxDelayTest(
		HANDLE            hDev
		);

	API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_RXDelayTest(
		HANDLE            hDev
		);
#ifdef __cplusplus 
}
#endif

#endif // __WTAPI_SRIO_COM_H