#pragma once


// SPI控制地址
#define SPI_BASE_OFFSET   0x00001000  // SRIO   基地址
//#define SPI_BASE_OFFSET   0x000F0000  // 开发板 基地址

// AXI QUAD SPI 寄存器
#define SPI_SRR_OFFSET      (SPI_BASE_OFFSET|0x00000040)
#define SPI_SPICR_OFFSET    (SPI_BASE_OFFSET|0x00000060)
#define SPI_SPISR_OFFSET    (SPI_BASE_OFFSET|0x00000064)
#define SPI_DTR_OFFSET      (SPI_BASE_OFFSET|0x00000068)
#define SPI_DRR_OFFSET      (SPI_BASE_OFFSET|0x0000006C)
#define SPI_SPISSR_OFFSET   (SPI_BASE_OFFSET|0x00000070)
#define SPI_TFIFO_OFFSET    (SPI_BASE_OFFSET|0x00000074)
#define SPI_RFIFO_OFFSET    (SPI_BASE_OFFSET|0x00000078)
#define SPI_DGIER_OFFSET    (SPI_BASE_OFFSET|0x0000001C)
#define SPI_IPISR_OFFSET    (SPI_BASE_OFFSET|0x00000020)	// R/TOW
#define SPI_IPIER_OFFSET    (SPI_BASE_OFFSET|0x00000028)

// Extended SPI Flash Command
#define FLASH_CMD_RSTEN     0x66    // 复位
#define FLASH_CMD_RSTMEM    0x99    // 复位跟随命令

#define FLASH_CMD_READID    0x9F
#define FLASH_CMD_READSN    0x4B

#define FLASH_CMD_READ      0x03		// 3字节地址读命令
#define FLASH_CMD_4READ     0x13		// 4字节地址读命令
#define FLASH_CMD_FREAD     0x0B		//				

#define FLASH_CMD_WEN       0x06		// Write Enable
#define FLASH_CMD_WDIS      0x04		// Write Disable

// 不同芯片对Block和Sector的命名可能不一样
#define FLASH_CMD_RDSR      0x05        // 读FLASH状态寄存器命令
#define FLASH_CMD_RDCR      0x35        // 读FLASH Configuration寄存器命令
#define FLASH_CMD_WRR       0x01        // 写FLASH寄存器命令

#define FLASH_CMD_SERASE    0x20        // Sector Erase
#define FLASH_CMD_4SERASE   0x21        // Sector Erase 4Byte地址
#define FLASH_CMD_BERASE    0xD8        // Block Erase
#define FLASH_CMD_4BERASE   0xDC        // Block Erase  4Byte地址
#define FLASH_CMD_CERASE    0xC7        // Chip Erase   全芯片擦除

// 单次写入最大256字节，且不能超过256 page边界
#define FLASH_CMD_PP        0x02        // Page Program
#define FLASH_CMD_4PP       0x12        // Page Program 4Byte地址

#define FLASH_CMD_RSTSREG   0x05        // Read Status Register

// Quad CMD
/*
 * Definitions of the commands shown in this example.
 */
#define FLASH_CMD_QUAD_WRITE		0x32 /* Quad Input Fast Program */
#define FLASH_CMD_DUAL_READ		    0x3B /* Dual Output Fast Read */
#define FLASH_CMD_DUAL_IO_READ		0xBB /* Dual IO Fast Read */
#define FLASH_CMD_QUAD_READ		    0x6B /* Quad Output Fast Read */
#define FLASH_CMD_QUAD_IO_READ		0xEB /* Quad IO Fast Read */


 // SPI flash 读写接口

	  /*
	  * WTAPI_SPI_Init()
	  *
	  * SPI初始化.
	  *
	  * Arguments:
	  *	hDev        - 设备控制句柄
	  *
	  * Return Value:
	  *	成功或者错误类型.
	  */
INT32 FUNC_CALL WTAPI_SPI_Init(
	HANDLE            hDev
);

/*
* WTAPI_SPI_Read()
*
* SPI读.
*
* Arguments:
*	hDev        - 设备控制句柄
*	offset      - 读起始偏移
*	pLen        - 读长度,返回实际读取长度
*	pBuf        - 读缓存空间
*
* Return Value:
*	成功或者错误类型.
*/
INT32 FUNC_CALL WTAPI_SPI_Read(
	HANDLE            hDev,
	UINT32            offset,
	PUINT32           pLen,
	PUINT8            pBuf
);

/*
* WTAPI_SPI_Write()
*
* SPI写.
*
* Arguments:
*	hDev        - 设备控制句柄
*	offset      - 写起始偏移地址
*	pLen        - 传递写长度，返回实际写入长度
*	pBuf        - 数据缓存空间
*
* Return Value:
*	成功或者错误类型.
*/
INT32 FUNC_CALL WTAPI_SPI_Write(
	HANDLE            hDev,
	UINT32            offset,
	PUINT32           pLen,
	PUINT8            pBuf
);

/*
* WTAPI_SPI_Read()
*
* SPI读.
*
* Arguments:
*	hDev        - 设备控制句柄
*	offset      - 读起始偏移
*	pLen        - 读长度,返回实际读取长度
*	pBuf        - 读缓存空间
*
* Return Value:
*	成功或者错误类型.
*/
INT32 FUNC_CALL WTAPI_SPI_QuadRead(
	HANDLE            hDev,
	UINT32            offset,
	PUINT32           pLen,
	PUINT8            pBuf
);

/*
* WTAPI_SPI_Write()
*
* SPI写.
*
* Arguments:
*	hDev        - 设备控制句柄
*	offset      - 写起始偏移地址
*	pLen        - 传递写长度，返回实际写入长度
*	pBuf        - 数据缓存空间
*
* Return Value:
*	成功或者错误类型.
*/
INT32 FUNC_CALL WTAPI_SPI_QuadWrite(
	HANDLE            hDev,
	UINT32            offset,
	PUINT32           pLen,
	PUINT8            pBuf
);

/*
* WTAPI_SPI_BlockErase()
*
* SPI块擦除.
*
* Arguments:
*	hDev        - 设备控制句柄
*	offset      - 通过偏移地址指定要擦除的块
*
* Return Value:
*	成功或者错误类型.
*/
INT32 FUNC_CALL WTAPI_SPI_BlockErase(
	HANDLE            hDev,
	UINT32            offset
);

/*
* WTAPI_SPI_ChipErase()
*
* SPI全部数据擦除.
*
* Arguments:
*	hDev        - 设备控制句柄
*
* Return Value:
*	成功或者错误类型.
*/
INT32 FUNC_CALL WTAPI_SPI_ChipErase(
	HANDLE            hDev
);

INT32 FUNC_CALL WTAPI_SPI_ReadID(HANDLE hDev, PUINT8 pBuf);
INT32 FUNC_CALL WTAPI_SPI_QuadMode(HANDLE hDev, BOOL sw);
BOOL FUNC_CALL WTAPI_SPI_IsQuadMode(HANDLE hDev);