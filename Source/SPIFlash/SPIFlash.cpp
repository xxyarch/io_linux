#define _BUILD_SRIO_API_DLL

#include "../../Include/WTAPI_SRIO_COM.h"
#include "../SRIO/SRIO.h"
#include "SPIFlash.h"
#include "../MicroDelay/MicroDelay.h"

// WTAPI_SPI_Read 函数被编译器优化后读数会有问题。此处关闭优化。
#pragma optimize("", off)

#define ReadWithDelay(reg)			pSrioDev->ReadReg(reg);
#define WriteWithDelay(reg, val)    pSrioDev->WriteReg(reg, val);MicroTimer::MicroDelay(10)
#define WriteNoDelay(reg, val)      pSrioDev->WriteReg(reg, val)

// SPI 每次写和擦除之前需要打开写使能，单次写或擦除之后写使能自动关闭。
VOID SpiWriteEn(SRIO*  pSrioDev)
{
	UINT32 tempData = 0;

	WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6);	 // 收发FIFO复位
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186);	 // 禁止通信，解复位
	WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_WEN);	 // 写使能
	WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000);	 // 打开片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086);    // 取消禁止发送位，开始SPI协议数据发送

	do { 
		tempData = ReadWithDelay(SPI_IPISR_OFFSET);
	} while ((tempData & 0x00000004) == 0x00000000);  // 检查SPI数据是否发送完成
	WriteWithDelay(SPI_IPISR_OFFSET, tempData);		  // 清除状态标志

	WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFF);    // 关闭片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186);     // 禁止通信，收发FIFO复位
	return;
}

// 写或者擦除操作是否完成
BOOL SpiWriteComplete(SRIO*  pSrioDev)
{
	UINT32 tempData = 0;
	WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6U);	// 收发FIFO复位
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	// 禁止通信，解复位

	WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_RSTSREG);  // 读取状态寄存器
	WriteWithDelay(SPI_DTR_OFFSET, 0x000000FF);			// 写入dummy数据
	
	WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000U);	 // 打开片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086U);	 // 取消禁止发送位，开始SPI协议数据发送

	do {
		tempData = ReadWithDelay(SPI_IPISR_OFFSET);
	} while ((tempData & 0x00000004U) == 0x00000000U); // 检查SPI数据是否发送完成

	WriteWithDelay(SPI_IPISR_OFFSET, tempData);		 // 清除状态标志

	WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFFU);	 // 关闭片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	 // 禁止通信，收发FIFO复位

	for (UINT32 i = 0; i < 2; i++) {
		tempData = ReadWithDelay(SPI_DRR_OFFSET);	 // 第1个是无效数据，第二个是需要的值
	}

	if (tempData & 0x00000001) {
		return FALSE;		// 写操作还未处理完成
	}
	return TRUE;
}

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
) {
	SRIO*  pSrioDev = (SRIO*)hDev;

	if (pSrioDev == NULL)
		return  SRIO_ERR_PARAM;

	WriteWithDelay(SPI_SRR_OFFSET, 0x0000000A);		// 复位AXI Quad SPI IP核
	WriteWithDelay(SPI_IPIER_OFFSET, 0x00003FFF);	// 使能所有中断
	WriteWithDelay(SPI_DGIER_OFFSET, 0x80000000);	// 打开中断使能
	WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFF);	// 关闭片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186);	// 禁止通信，收发FIFO复位

	return SRIO_API_SUCCESS;
}


/*
* WTAPI_SPI_Read()
*
* SPI读.
*
* Arguments:
*	hDev        - 设备控制句柄
*	offset      - 读起始偏移,偏移地址值不能大于16M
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
) {
	SRIO*  pSrioDev = (SRIO*)hDev;
	UINT32 glbReadCnt = 0;	// 全局读取计数
	UINT32 sigReadCnt = 0;	// 单次读取计数
	UINT32 tempData = 0;

	if ((pSrioDev == NULL) || (offset >= 0x01000000U) || (pLen == NULL) || (pBuf == NULL))
		return  SRIO_ERR_PARAM;

	if (offset + (*pLen) >= 0x01000000U) {
		*pLen = 0x01000000U - offset;
	}

	while (glbReadCnt < *pLen) {

		WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6U);	// 收发FIFO复位
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	// 禁止通信，解复位

		WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_READ); // 3字节地址数据读取命令写入
		WriteWithDelay(SPI_DTR_OFFSET, (offset >> 16) & 0x000000FFU);	// 地址第3字节写入
		WriteWithDelay(SPI_DTR_OFFSET, (offset >> 8) & 0x000000FFU);	// 地址第2字节写入
		WriteWithDelay(SPI_DTR_OFFSET, offset & 0x000000FFU);			// 地址最低节写入

		// Dumny数据写入
		tempData = ReadWithDelay(SPI_SPISR_OFFSET);
		for (sigReadCnt = 0; 
			(glbReadCnt < *pLen) &&	// 未超长
			((sigReadCnt == 0)||(((offset + sigReadCnt)&0x7F) != 0)) &&// 每次读取不跨128字节边界
			((tempData & 0x8) != 0x8)
			; sigReadCnt++) {
			WriteNoDelay(SPI_DTR_OFFSET, 0x000000FFU);
			glbReadCnt++;
		}

		WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000U);	 // 打开片选信号S#
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086U);	 // 取消禁止发送位，开始SPI协议数据发送

		do {
			tempData = ReadWithDelay(SPI_IPISR_OFFSET);
		} while ((tempData & 0x00000004U) == 0x00000000U); // 检查SPI数据是否发送完成

		WriteWithDelay(SPI_IPISR_OFFSET, tempData);		 // 清除状态标志

		WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFFU);	 // 关闭片选信号S#
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	 // 禁止通信，收发FIFO复位

		// 读取数据
		for (UINT32 i = 0; i < 4; i++) {	// 前4个是无效数据，从FIFO中读取出来丢弃
			tempData = ReadWithDelay(SPI_DRR_OFFSET);
		}
		for (UINT32 i = 0; i < sigReadCnt; i++) {
			pBuf[glbReadCnt - sigReadCnt + i] = (UINT8)ReadWithDelay(SPI_DRR_OFFSET);
		}
		offset = offset + sigReadCnt;
	}

	return SRIO_API_SUCCESS;
}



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
) {
	SRIO*  pSrioDev = (SRIO*)hDev;
	UINT32 glbWriteCnt = 0;	// 全局写取计数
	UINT32 sigWriteCnt = 0;	// 单次写取计数
	UINT32 tempData = 0;

	if ((pSrioDev == NULL) || (offset >= 0x01000000U) || (pLen == NULL) || (pBuf == NULL))
		return  SRIO_ERR_PARAM;

	if ((offset + (*pLen)) >= 0x01000000U) {
		*pLen = 0x01000000U - offset;
	}

	for (glbWriteCnt = 0; glbWriteCnt < *pLen; ) {
		SpiWriteEn(pSrioDev);

		WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6U);	// 收发FIFO复位
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	// 禁止通信，解复位

		WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_PP);   // Page Program命令
		WriteWithDelay(SPI_DTR_OFFSET, (offset >> 16) & 0x000000FFU);	// 地址第3字节写入
		WriteWithDelay(SPI_DTR_OFFSET, (offset >> 8) & 0x000000FFU);	// 地址第2字节写入
		WriteWithDelay(SPI_DTR_OFFSET, offset & 0x000000FFU);			// 地址最低节写入

		// 单次写不能跨越Page（256B）边界
		tempData = ReadWithDelay(SPI_SPISR_OFFSET);
		for (sigWriteCnt = 0; (glbWriteCnt < *pLen) && 
			(((offset & 0x7F) != 0) || (sigWriteCnt == 0))&& 
			((tempData & 0x8) != 0x8); 
			sigWriteCnt++) {
			WriteNoDelay(SPI_DTR_OFFSET, (UINT32)pBuf[glbWriteCnt]);
			offset++;
			glbWriteCnt++;
		}

		WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000U);	 // 打开片选信号S#
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086U);	 // 取消禁止发送位，开始SPI协议数据发送

		do {
			tempData = ReadWithDelay(SPI_IPISR_OFFSET);
		} while ((tempData & 0x00000004U) == 0x00000000U); // 检查SPI数据是否发送完成

		WriteWithDelay(SPI_IPISR_OFFSET, tempData);		 // 清除状态标志

		WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFFU);	 // 关闭片选信号S#
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	 // 禁止通信，收发FIFO复位

		while (!SpiWriteComplete(pSrioDev)) { 
			MicroTimer::MicroDelay(10);
		}
	}

	return SRIO_API_SUCCESS;
}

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
) {
	SRIO*  pSrioDev = (SRIO*)hDev;
	UINT32 tempData = 0;

	if ((pSrioDev == NULL) || (offset >= 0x01000000U))
		return  SRIO_ERR_PARAM;

	SpiWriteEn(pSrioDev);

	WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6U);	// 收发FIFO复位
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	// 禁止通信，解复位

	WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_BERASE);               // Block Erase命令
	WriteWithDelay(SPI_DTR_OFFSET, (offset >> 16) & 0x000000FFU);	// 地址第3字节写入
	WriteWithDelay(SPI_DTR_OFFSET, (offset >> 8) & 0x000000FFU);	// 地址第2字节写入
	WriteWithDelay(SPI_DTR_OFFSET, offset & 0x000000FFU);			// 地址最低节写入

	WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000U);	 // 打开片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086U);	 // 取消禁止发送位，开始SPI协议数据发送

	do {
		tempData = ReadWithDelay(SPI_IPISR_OFFSET);
	} while ((tempData & 0x00000004U) == 0x00000000U); // 检查SPI数据是否发送完成

	WriteWithDelay(SPI_IPISR_OFFSET, tempData);		   // 清除状态标志
													   
	WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFFU);	   // 关闭片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	   // 禁止通信，收发FIFO复位

	while (!SpiWriteComplete(pSrioDev)) {
		MicroTimer::MicroDelay(10);
	}

	return SRIO_API_SUCCESS;
}

/*
* WTAPI_SPI_ChipErase()
*
* SPI全擦除.
*
* Arguments:
*	hDev        - 设备控制句柄
*
* Return Value:
*	成功或者错误类型.
*/
INT32 FUNC_CALL WTAPI_SPI_ChipErase(
	HANDLE            hDev
) {
	SRIO*  pSrioDev = (SRIO*)hDev;
	UINT32 tempData = 0;

	if (pSrioDev == NULL)
		return  SRIO_ERR_PARAM;

	SpiWriteEn(pSrioDev);
	WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6U);	// 收发FIFO复位
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	// 禁止通信，解复位

	WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_CERASE);// Chip Erase命令

	WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000U);	 // 打开片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086U);	 // 取消禁止发送位，开始SPI协议数据发送

	do {
		tempData = ReadWithDelay(SPI_IPISR_OFFSET);
	} while ((tempData & 0x00000004U) == 0x00000000U); // 检查SPI数据是否发送完成

	WriteWithDelay(SPI_IPISR_OFFSET, tempData);		 // 清除状态标志

	WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFFU);	 // 关闭片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	 // 禁止通信，收发FIFO复位

	while (!SpiWriteComplete(pSrioDev)) {
		MicroTimer::MicroDelay(10);
	}

	return SRIO_API_SUCCESS;
}


/*
* WTAPI_SPI_QuadRead()
*
* SPI读.
*
* Arguments:
*	hDev        - 设备控制句柄
*	offset      - 读起始偏移,偏移地址值不能大于16M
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
) {
	SRIO*  pSrioDev = (SRIO*)hDev;
	UINT32 glbReadCnt = 0;	// 全局读取计数
	UINT32 sigReadCnt = 0;	// 单次读取计数
	UINT32 tempData = 0;

	if ((pSrioDev == NULL) || (offset >= 0x01000000U) || (pLen == NULL) || (pBuf == NULL))
		return  SRIO_ERR_PARAM;

	if (offset + (*pLen) >= 0x01000000U) {
		*pLen = 0x01000000U - offset;
	}

	while (glbReadCnt < *pLen) {

		WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6U);	// 收发FIFO复位
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	// 禁止通信，解复位

		WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_QUAD_READ); // 3字节地址数据读取命令写入
		WriteWithDelay(SPI_DTR_OFFSET, (offset >> 16) & 0x000000FFU);	// 地址第3字节写入
		WriteWithDelay(SPI_DTR_OFFSET, (offset >> 8) & 0x000000FFU);	// 地址第2字节写入
		WriteWithDelay(SPI_DTR_OFFSET, offset & 0x000000FFU);			// 地址最低节写入

		for (UINT32 i = 0; i < 4; i++) {	// QUAD_READ 需要再写4个冗余数据进去
			WriteWithDelay(SPI_DTR_OFFSET, 0x000000FFU);
		}

		// Dumny数据写入
		tempData = ReadWithDelay(SPI_SPISR_OFFSET);
		for (sigReadCnt = 0;
			(glbReadCnt < *pLen) &&	// 未超长
			((sigReadCnt == 0) || (((offset + sigReadCnt) & 0x7F) != 0))&& // 每次读取不跨128字节边界
			((tempData & 0x8) != 0x8)
			; sigReadCnt++) {
			WriteNoDelay(SPI_DTR_OFFSET, 0x000000FFU);
			glbReadCnt ++;
			tempData = ReadWithDelay(SPI_SPISR_OFFSET);
		}

		WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000U);	 // 打开片选信号S#
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086U);	 // 取消禁止发送位，开始SPI协议数据发送

		do {
			tempData = ReadWithDelay(SPI_IPISR_OFFSET);
		} while ((tempData & 0x00000004U) == 0x00000000U); // 检查SPI数据是否发送完成

		WriteWithDelay(SPI_IPISR_OFFSET, tempData);		 // 清除状态标志

		WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFFU);	 // 关闭片选信号S#
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	 // 禁止通信，收发FIFO复位

		// 读取数据
		for (UINT32 i = 0; i < 8; i++) {	// 前8个是无效数据，从FIFO中读取出来丢弃
			tempData = ReadWithDelay(SPI_DRR_OFFSET);
		}
		for (UINT32 i = 0; i < sigReadCnt; i++) {
			tempData = ReadWithDelay(SPI_DRR_OFFSET);
			pBuf[glbReadCnt - sigReadCnt + i] = (UINT8)tempData;
		}
		offset = offset + sigReadCnt;
	}

	return SRIO_API_SUCCESS;
}



/*
* WTAPI_SPI_QuadWrite()
*
* Quad 模式的 SPI写.在Winbond FLASH上测试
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
) {
	SRIO*  pSrioDev = (SRIO*)hDev;
	UINT32 glbWriteCnt = 0;	// 全局写取计数
	UINT32 sigWriteCnt = 0;	// 单次写取计数
	UINT32 tempData = 0;

	if ((pSrioDev == NULL) || (offset >= 0x01000000U) || (pLen == NULL) || (pBuf == NULL))
		return  SRIO_ERR_PARAM;

	if ((offset + (*pLen)) >= 0x01000000U) {
		*pLen = 0x01000000U - offset;
	}

	for (glbWriteCnt = 0; glbWriteCnt < *pLen; ) {
		SpiWriteEn(pSrioDev);

		WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6U);	// 收发FIFO复位
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	// 禁止通信，解复位

		WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_QUAD_WRITE);   // Page Program命令
		WriteWithDelay(SPI_DTR_OFFSET, (offset >> 16) & 0x000000FFU);	// 地址第3字节写入
		WriteWithDelay(SPI_DTR_OFFSET, (offset >> 8) & 0x000000FFU);	// 地址第2字节写入
		WriteWithDelay(SPI_DTR_OFFSET, offset & 0x000000FFU);			// 地址最低节写入

		// 单次写不能跨越Page（256B）边界
		tempData = ReadWithDelay(SPI_SPISR_OFFSET);
		for (sigWriteCnt = 0; (glbWriteCnt < *pLen) && (((offset & 0x7F) != 0) || (sigWriteCnt == 0))&&((tempData&0x8) != 0x8); sigWriteCnt++) {
			WriteNoDelay(SPI_DTR_OFFSET, (UINT32)pBuf[glbWriteCnt]);
			offset++;
			glbWriteCnt++;
			tempData = ReadWithDelay(SPI_SPISR_OFFSET);
		}

		WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000U);	 // 打开片选信号S#
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086U);	 // 取消禁止发送位，开始SPI协议数据发送

		do {
			tempData = ReadWithDelay(SPI_IPISR_OFFSET);
		} while ((tempData & 0x00000004U) == 0x00000000U); // 检查SPI数据是否发送完成

		WriteWithDelay(SPI_IPISR_OFFSET, tempData);		 // 清除状态标志

		WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFFU);	 // 关闭片选信号S#
		WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	 // 禁止通信，收发FIFO复位

		while (!SpiWriteComplete(pSrioDev)) {
			MicroTimer::MicroDelay(10);
		}
	}

	return SRIO_API_SUCCESS;
}

INT32 FUNC_CALL WTAPI_SPI_ReadID(
	HANDLE            hDev,
	PUINT8            pBuf
) {
	SRIO*  pSrioDev = (SRIO*)hDev;
	UINT32 tempData = 0;

	if ((pSrioDev == NULL) || (pBuf == NULL))
		return  SRIO_ERR_PARAM;

	WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6U);	// 收发FIFO复位
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	// 禁止通信，解复位

	WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_READID); // 3字节地址数据读取命令写入	
	for (UINT32 i = 0; i < 12; i++) {
		WriteNoDelay(SPI_DTR_OFFSET, 0x00000000U);
	}

	WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000U);	 // 打开片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086U);	 // 取消禁止发送位，开始SPI协议数据发送

	do {
		tempData = ReadWithDelay(SPI_IPISR_OFFSET);
	} while ((tempData & 0x00000004U) == 0x00000000U); // 检查SPI数据是否发送完成

	WriteWithDelay(SPI_IPISR_OFFSET, tempData);		 // 清除状态标志

	WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFFU);	 // 关闭片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	 // 禁止通信，收发FIFO复位

	tempData = ReadWithDelay(SPI_DRR_OFFSET);        // 第一个数据丢弃
	for (UINT32 i = 0; i < 8; i++) {
		tempData = ReadWithDelay(SPI_DRR_OFFSET);
		pBuf[i] = (UINT8)tempData;
	}
	
	return SRIO_API_SUCCESS;
}

INT32 FUNC_CALL WTAPI_SPI_QuadMode(
	HANDLE            hDev,
	BOOL              sw              // TRUE: Quad Mode Enter  FALSE：Quad Mode Leave
) {
	SRIO*  pSrioDev = (SRIO*)hDev;
	UINT32 tempData = 0;

	if (pSrioDev == NULL)
		return  SRIO_ERR_PARAM;

	SpiWriteEn(pSrioDev);
	WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6U);	// 收发FIFO复位
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	// 禁止通信，解复位

	WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_WRR);  // 写FLASH状态寄存器	
	WriteWithDelay(SPI_DTR_OFFSET, 0x00000000U);
	WriteWithDelay(SPI_DTR_OFFSET, sw?0x00000002U: 0x00000000U); // 状态寄存器中Quad Mode 位

	WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000U);	 // 打开片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086U);	 // 取消禁止发送位，开始SPI协议数据发送

	do {
		tempData = ReadWithDelay(SPI_IPISR_OFFSET);
	} while ((tempData & 0x00000004U) == 0x00000000U); // 检查SPI数据是否发送完成

	WriteWithDelay(SPI_IPISR_OFFSET, tempData);		 // 清除状态标志

	WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFFU);	 // 关闭片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	 // 禁止通信

	while (!SpiWriteComplete(pSrioDev)) {
		MicroTimer::MicroDelay(10);
	}
	return SRIO_API_SUCCESS;
}

BOOL FUNC_CALL WTAPI_SPI_IsQuadMode(
	HANDLE            hDev
) {
	SRIO*  pSrioDev = (SRIO*)hDev;
	UINT32 tempData = 0;

	if (pSrioDev == NULL)
		return  FALSE;

	WriteWithDelay(SPI_SPICR_OFFSET, 0x000001E6U);	// 收发FIFO复位
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	// 禁止通信，解复位

	WriteWithDelay(SPI_DTR_OFFSET, FLASH_CMD_RDCR); // 3字节地址数据读取命令写入	
	WriteWithDelay(SPI_DTR_OFFSET, 0x00000000U);    // 增加一个冗余数据

	WriteWithDelay(SPI_SPISSR_OFFSET, 0x00000000U);	 // 打开片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000086U);	 // 取消禁止发送位，开始SPI协议数据发送

	do {
		tempData = ReadWithDelay(SPI_IPISR_OFFSET);
	} while ((tempData & 0x00000004U) == 0x00000000U); // 检查SPI数据是否发送完成

	WriteWithDelay(SPI_IPISR_OFFSET, tempData);		 // 清除状态标志

	WriteWithDelay(SPI_SPISSR_OFFSET, 0xFFFFFFFFU);	 // 关闭片选信号S#
	WriteWithDelay(SPI_SPICR_OFFSET, 0x00000186U);	 // 禁止通信，收发FIFO复位

	tempData = ReadWithDelay(SPI_DRR_OFFSET);        // 第一个数据丢弃
	tempData = ReadWithDelay(SPI_DRR_OFFSET);        // 第二个数据有效
	if ((tempData & 0x2) == 0x2) {
		return TRUE;
	}

	return FALSE;
}

#pragma optimize("", on)