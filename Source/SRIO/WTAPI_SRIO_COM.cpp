#define _BUILD_SRIO_API_DLL

#include "../../Include/WTAPI_SRIO_COM.h"
#include "SRIO.h"
#include <stdlib.h>
#include <stddef.h>
#include <time.h>
#include <fstream>
#include <iostream>
#include <string>
#include<algorithm>
#include <thread>
#include<condition_variable>

#pragma comment(lib,"SetupAPI.lib")

#include <Shlwapi.h>
#pragma comment(lib,"shlwapi.lib")

API_EXPORT  UINT32 FUNC_CALL WTAPI_SRIO_DeviceEnum(
	PSRIO_DEVINFO     pDevInfo
)
{
	return SRIO::DeviceEnum(pDevInfo);
}

/*
* WTAPI_SRIO_OpenChannel()
*
* ¥Úø®…Ë±∏.
*
* Arguments:
*  instance - µ⁄º∏’≈ø®(0-7).
*  channel  - µ⁄º∏∏ˆÕ®µ¿(0-1).
*  hDev     - ∑µªÿ…Ë±∏øÿ÷∆æ‰±˙.
*
* Return Value:
*  ∑µªÿ…Ë±∏æ‰±˙.
*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_OpenChannel(
	UINT32             instance,
	UINT32             channel,
	PHANDLE            pHandle
)
{

	return SRIO::OpenChannel(instance, channel, *pHandle);
}

/*
* SRIO_DeviceClose()
*
* πÿ±’…Ë±∏.
*
* Arguments:
*	hDev - …Ë±∏øÿ÷∆æ‰±˙
*
* Return Value:
*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
*/

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_CloseChannel(
	HANDLE            hDev
)
{
	if(!SRIO::HandleCheck(hDev)){
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO::CloseChannel(hDev);
	return SRIO_API_SUCCESS;
}

/*
* WTAPI_SRIO_ResetChannel()
*
* Õ®µ¿»´æ÷∏¥Œª£¨ª·∏¥ŒªSRIO IP∫À
*
* Arguments:
*	hDev - …Ë±∏øÿ÷∆æ‰±˙
*
* Return Value:
*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_ResetChannel(
	HANDLE            hDev
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;
	srio->ResetChannel();
	return SRIO_API_SUCCESS;
}


/*
	* WTAPI_SRIO_SetLocalID()
	*
	* …Ë÷√SRIO◊‹œﬂ±æµÿID.
	*
	* Arguments:
	*	hDev - …Ë±∏øÿ÷∆æ‰±˙
	*	id   - SRIO◊‹œﬂID÷µ
	*
	* Return Value:
	*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
	*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetLocalID(
	HANDLE            hDev,
	UINT16            id
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	UINT32 hostId = 0;
	UINT32 extFeature = 0;
	UINT32 baseDevID = 0;

	WTAPI_SRIO_RegRead(hDev, CSR_HOST_DID, &hostId);
	if ((hostId & 0xFFFF) != 0xFFFF)
		return SRIO_ERR_HOST_LOCK;

	WTAPI_SRIO_RegRead(hDev, CAR_ELE_FEATURES, &extFeature);

	if (extFeature & 0x10) {
		baseDevID = (UINT32)id;        // 16bit ID ƒ£ Ω
	}
	else {
		baseDevID = ((UINT32)id) << 16;// 8bit ID ƒ£ Ω
	}

	WTAPI_SRIO_RegWrite(hDev, CSR_BASE_DID, baseDevID);


	return SRIO_API_SUCCESS;
}


/*
	* WTAPI_SRIO_GetLocalID()
	*
	* ªÒ»°SRIO◊‹œﬂ±æµÿID.
	*
	* Arguments:
	*	hDev - …Ë±∏øÿ÷∆æ‰±˙
	*	pID  - ∑µªÿSRIO◊‹œﬂID
	*
	* Return Value:
	*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
	*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_GetLocalID(
	HANDLE            hDev,
	PUINT16           pID
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	UINT32 extFeature = 0;
	UINT32 baseDevID = 0;
	WTAPI_SRIO_RegRead(hDev, CAR_ELE_FEATURES, &extFeature);
	WTAPI_SRIO_RegRead(hDev, CSR_BASE_DID, &baseDevID);
	if (extFeature & 0x10) { // 16ŒªøÌSRIO ID
		*pID = (UINT16)(baseDevID & 0xFFFF);
	}
	else {
		*pID = (UINT16)((baseDevID >> 16) & 0xFF);
	}
	return SRIO_API_SUCCESS;
}

/*
	* WTAPI_SRIO_GetPortStatus()
	*
	* ªÒ»°SRIO◊‹œﬂ¡¥¬∑◊¥Ã¨.
	*
	* Arguments:
	*	hDev       - …Ë±∏øÿ÷∆æ‰±˙
	*	pPortInfo  - SRIO∂Àø⁄¡¥¬∑◊¥Ã¨
	*
	* Return Value:
	*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
	*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_GetPortStatus(
	HANDLE             hDev,
	PSRIO_PORT_INFO    pPortInfo
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO *srio = (SRIO *)hDev;
	srio->GetPortStatus(*pPortInfo);
	return SRIO_API_SUCCESS;
}


/*
* WTAPI_SRIO_SetRate()
*
* …Ë÷√SRIO◊‹œﬂÕ®µ¿ÀŸ¬ .
*
* Arguments:
*	hDev - …Ë±∏øÿ÷∆æ‰±˙
*	rate - SRIO◊‹œﬂÀŸ¬ 
*        - 1:œﬂÀŸ¬ 1.25G
*        - 2:œﬂÀŸ¬ 2.5G
*        - 3:œﬂÀŸ¬ 3.125G
*        - 5:œﬂÀŸ¬ 5G
*        - 6:œﬂÀŸ¬ 6.25G
*
* Return Value:
*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetRate(
	HANDLE            hDev,
	UINT32            rate
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO *srio = (SRIO *)hDev;

	return srio->SetRate(rate);
}


/*
	* WTAPI_SRIO_GetRate()
	*
	*  ªÒ»°SRIO◊‹œﬂÕ®µ¿ÀŸ¬ .
	*
	* Arguments:
	*	hDev - …Ë±∏øÿ÷∆æ‰±˙
	*	pRate- SRIO◊‹œﬂÀŸ¬ 
	*        - 1:œﬂÀŸ¬ 1.25G
	*        - 2:œﬂÀŸ¬ 2.5G
	*        - 3:œﬂÀŸ¬ 3.125G
	*        - 5:œﬂÀŸ¬ 5G
	*        - 6:œﬂÀŸ¬ 6.25G
	*
	* Return Value:
	*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
	*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_GetRate(
	HANDLE            hDev,
	PUINT32           pRate
) {

	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO *srio = (SRIO *)hDev;

	srio->GetRate(*pRate);

	return SRIO_API_SUCCESS;
}

/*
* WTAPI_SRIO_GetVersion()
*
* ªÒ»°SRIO◊‹œﬂ¡¥¬∑◊¥Ã¨.
*
* Arguments:
*	hDev       - …Ë±∏øÿ÷∆æ‰±˙
*	pVer       - ∞Ê±æ–≈œ¢
*
* Return Value:
*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_GetVersion(
	HANDLE             hDev,
	PSRIO_VERSION      pVer
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO *srio = (SRIO *)hDev;

	srio->GetVersion(pVer);

	return SRIO_API_SUCCESS;
}

/*
* WTAPI_SRIO_BuildInTest()
*
* ◊‘≤‚ ‘.∑µªÿµÁ—π°¢Œ¬∂»°¢ ±÷”µ»–≈œ¢
*
* Arguments:
*	hDev       - …Ë±∏øÿ÷∆æ‰±˙
*	pBitInfo   - ◊‘≤‚ ‘–≈œ¢
*
* Return Value:
*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_BuildInTest(
	HANDLE             hDev,
	PSRIO_BIT_INFO     pBitInfo
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO *srio = (SRIO *)hDev;

	pBitInfo->temperature = srio->xadc.GetTemp(SYSMON::CUR);
	pBitInfo->vccint = srio->xadc.GetVaux(SYSMON::CUR);
	pBitInfo->vccaux = srio->xadc.GetVaux(SYSMON::CUR);
	pBitInfo->vccbram = srio->xadc.GetVbram(SYSMON::CUR);

	return SRIO_API_SUCCESS;
}


/*
* WTAPI_SRIO_FirmwareUpdate()
*
* FPGAπÃº˛∏¸–¬∫Ø ˝.
*
* Arguments:
*	instance    - ∞Âø®–Ú∫≈£¨±Ì æ∏¸–¬µ⁄º∏’≈SRIOø®µƒFlash£¨¥”0ø™ ºº∆ ˝°£
*	fileName    - πÃº˛Œƒº˛√˚≥∆
*	pProgress   - πÃº˛∏¸–¬Ω¯∂»£¨
*                 ProgressΩ¯∂»÷µ0-10000±Ì æ≤¡≥˝Ω¯∂»
*                 ProgressΩ¯∂»÷µ10000-20000±Ì æ–¥»ÎΩ¯∂»
*                 ProgressΩ¯∂»÷µ20000-30000±Ì æ—È÷§Ω¯∂»
*
* Return Value:
*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
*/
API_EXPORT INT32 FUNC_CALL WTAPI_SRIO_FirmwareUpdate(
	UINT32            instance,
	const wchar_t    *fileName,
	volatile UINT32  *pProgress
) {
	if ((instance >= SRIO_MAX_DEV) || (fileName == NULL) || (pProgress == NULL))
		return  SRIO_ERR_PARAM;

	return SRIO::FirmwareUpdate(instance, fileName, pProgress);

}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetOption(
	HANDLE            hDev,
	UINT32            option,
	PVOID             optVal,
	UINT32            valLen
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO *srio = (SRIO *)hDev;

	switch (option)
	{
	case OPTION_TIME_MODE:
		if (valLen < sizeof(UINT32)) {
			return  SRIO_ERR_PARAM;
		}
		if (!optVal) {
			return  SRIO_ERR_PARAM;
		}
		WTAPI_TIME_MODE_Set(hDev, (*(PUINT32)optVal));
		break;
	case OPTION_TRESP_SOFT:
		if (valLen < sizeof(UINT32)) {
			return  SRIO_ERR_PARAM;
		}
		if (!optVal) {
			return  SRIO_ERR_PARAM;
		}

		//srio->SoftRespSet((*(PUINT32)optVal)?true:false);
		WTAPI_SRIO_SetRspEn(hDev, (*(PUINT32)optVal));
		break;
	case OPTION_IRESP_WAIT:
		if (valLen < sizeof(UINT32)) {
			return  SRIO_ERR_PARAM;
		}
		if (!optVal) {
			return  SRIO_ERR_PARAM;
		}

		srio->SetHostRespWaitFlag((*(PUINT32)optVal) ? true : false);
		break;
	default:
		break;
	}
	return SRIO_API_SUCCESS;
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_GetOption(
	HANDLE            hDev,
	UINT32            option,
	UINT32            param,
	PVOID             optVal,
	PUINT32           plen
)
{

	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO *srio = (SRIO *)hDev;

	switch (option)
	{
	case OPTION_STAT_RECV:
		if ((*plen) < sizeof(SRIO_STATS)) {
			(*plen) = sizeof(SRIO_STATS);
			return  SRIO_ERR_PARAM;
		}
		if(!optVal) {
			return  SRIO_ERR_PARAM;
		}

		(*plen) = sizeof(SRIO_STATS);
		return srio->GetRecvStat(param, (PSRIO_STATS)optVal);

	case OPTION_STAT_SEND:
		if ((*plen) < sizeof(SRIO_STATS)) {
			(*plen) = sizeof(SRIO_STATS);
			return  SRIO_ERR_PARAM;
		}
		if (!optVal) {
			return  SRIO_ERR_PARAM;
		}

		(*plen) = sizeof(SRIO_STATS);
		return srio->GetSendStat(param, (PSRIO_STATS)optVal);

	case OPTION_STAT_SPECT:
		if ((*plen) < sizeof(SRIO_STATS)) {
			(*plen) = sizeof(SRIO_STATS);
			return  SRIO_ERR_PARAM;
		}
		if (!optVal) {
			return  SRIO_ERR_PARAM;
		}

		(*plen) = sizeof(SRIO_STATS);
		return srio->SpectGetStat(param, (PSRIO_STATS)optVal);
	case OPTION_TIME_MODE:
		if ((*plen) < sizeof(UINT32)) {
			(*plen) = sizeof(UINT32);
			return  SRIO_ERR_PARAM;
		}
		if (!optVal) {
			return  SRIO_ERR_PARAM;
		}

		(*plen) = sizeof(UINT32);

		(*(PUINT32)optVal) = srio->GetTimeMode();
		break;
	case OPTION_TRESP_SOFT:
		if ((*plen) < sizeof(UINT32)) {
			(*plen) = sizeof(UINT32);
			return  SRIO_ERR_PARAM;
		}
		if (!optVal) {
			return  SRIO_ERR_PARAM;
		}

		(*plen) = sizeof(UINT32);

		(*(PUINT32)optVal) = srio->SoftRespGet()?1:0;
		break;
	case OPTION_IRESP_WAIT:
		if ((*plen) < sizeof(UINT32)) {
			(*plen) = sizeof(UINT32);
			return  SRIO_ERR_PARAM;
		}
		if (!optVal) {
			return  SRIO_ERR_PARAM;
		}

		(*plen) = sizeof(UINT32);

		(*(PUINT32)optVal) = srio->GetHostRespWaitFlag() ? 1 : 0;
		break;
	case OPTION_WORK_STATUS:
		if ((*plen) < sizeof(SRIO_WORK_STATUS)) {
			(*plen) = sizeof(SRIO_WORK_STATUS);
			return  SRIO_ERR_PARAM;
		}
		if (!optVal) {
			return  SRIO_ERR_PARAM;
		}

		(*plen) = sizeof(SRIO_WORK_STATUS);

		srio->GetWorkStatus((*(SRIO_WORK_STATUS*)optVal));
		break;
	default:
		break;
	}
	
	return SRIO_API_SUCCESS;
}

/**********************************************************************************************/
// Õ®–≈ ≤Ÿ◊˜∫Ø ˝ 
// Õ®–≈ƒ£ Ωƒ¨»œ¥Úø™£¨÷ª–Ë“™Traceº‡øÿ ±”¶Ω´Õ®–≈πÿ±’°£

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_CommStart(
	HANDLE            hDev
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	srio->CommStart();
	return SRIO_API_SUCCESS;
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_CommStop(
	HANDLE            hDev
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	srio->CommStop();
	return SRIO_API_SUCCESS;
}

/**********************************************************************************************/
// Target ≤Ÿ◊˜∫Ø ˝ 

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetTargetCallback(
	HANDLE            hDev,
	UINT32			  type,
	SRIO_CALLBACK     call
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	switch (type & 0xF0000000)
	{
	case TARGET_CALLBACK_IO:
		srio->ioSetCallback(call);
		break;
	case TARGET_CALLBACK_DOORBELL:
		srio->dbSetCallback(call);
		break;
	default:
		return SRIO_ERR_PARAM;
	}
	return SRIO_API_SUCCESS;
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_TargetMmapWrite(
	HANDLE            hDev,
	UINT16			  id,
	UINT64			  addr,
	PVOID             buf,
	UINT32            size
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->MmapRmt2LocWrite(id, addr, buf, size);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_TargetMmapRead(
	HANDLE            hDev,
	UINT16			  id,
	UINT64			  addr,
	PVOID             buf,
	UINT32            size
) {
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->MmapRmt2LocRead(id, addr, buf, size);
}

/**********************************************************************************************/
// HOST ≤Ÿ◊˜∫Ø ˝ 

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_Doorbell(
	HANDLE            hDev,
	UINT16			  srcid,
	UINT16			  dstid,
	UINT16            dbInfo,
	UINT32            ctrl,
	UINT32            gap,
	UINT32            repeat
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->DoorbellSend(srcid, dstid, dbInfo, ctrl, gap);
}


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
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->Nread(srcid, dstid, destAddr, buf, len, ctrl,gap);
}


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
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->Nwrite(srcid, dstid, destAddr, buf, len, ctrl, gap, repeat);
}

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
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->Swrite(srcid, dstid, destAddr, buf, len, ctrl, gap, repeat);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_DataStream(
	HANDLE            hDev,
	UINT16			  srcid,
	UINT16			  dstid,
	PSRIO_DS_INFO	  cfg,
	UINT32            len,
	PVOID             buf,
	UINT32            gap,
	UINT32            repeat
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->Datastream(srcid, dstid, *cfg, buf, len, gap, repeat);
}


API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_Message(
	HANDLE            hDev,
	UINT16			  srcid,
	UINT16			  dstid,
	PSRIO_MSG_INFO	  msgCfg,
	UINT32			  len,
	PVOID             buf,
	UINT32            gap,
	UINT32            repeat
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->Message(srcid, dstid, *msgCfg, buf, len, gap, repeat);
}

/**********************************************************************************************/
// Œ¨ª§Ω”ø⁄∫Ø ˝

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_RegRead(
	HANDLE            hDev,
	UINT32			  regAddr,
	PUINT32			  pData
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->LocalRead(regAddr, pData);
}


API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_RegWrite(
	HANDLE            hDev,
	UINT32			  regAddr,
	UINT32			  data
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->LocalWrite(regAddr, data);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MaintRead(
	HANDLE            hDev,
	UINT16			  destID,
	UINT8			  hopCnt,
	UINT32			  offset,
	PUINT32			  pData
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->MaintRead(destID, hopCnt, offset, pData);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MaintWrite(
	HANDLE            hDev,
	UINT16			  destID,
	UINT8			  hopCnt,
	UINT32			  offset,
	UINT32			  data
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;
	
	return srio->MaintWrite(destID, hopCnt, offset, data);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MaintReset(
	HANDLE            hDev
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	srio->MaintReset();
	return SRIO_API_SUCCESS;
}

/**********************************************************************************************/
// º‡øÿΩ”ø⁄∫Ø ˝

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonConditionSet(
	HANDLE              hDev,
	UINT32              group,  // Ã·π©4◊Ècondition£¨◊Èƒ⁄”Î£¨◊Èº‰ªÚ
	SRIO_MON_CONDITION  monFilter,
	UINT32				direction,
	UINT32				type
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	srio->MonConditionSet(group, monFilter, direction, type);
	return SRIO_API_SUCCESS;
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonConditionClear(
	HANDLE              hDev,
	UINT32              group,
	UINT32				direction
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	srio->MonConditionClear(group, direction);
	return SRIO_API_SUCCESS;
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonConditionLogic(
	HANDLE              hDev,
	BOOL                eq,
	UINT32				direction
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	srio->MonConditionLogic(eq,direction);

	return SRIO_API_SUCCESS;
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonSetTrig(
	HANDLE                hDev,
	UINT32                deep,
	UINT32                offset,
	UINT32				  direction
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->MonSetTrig(deep, offset, direction);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonStart(
	HANDLE            hDev,
	UINT32            type,
	UINT32			  direction
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	switch (type)
	{
	case MON_MODE_NORMAL:
	case MON_MODE_FILTER:
	case MON_MODE_TRIG_S:
	case MON_MODE_TRIG_C:
		srio->MonSetMode(type,direction);
		break;
	default:
		return  SRIO_ERR_PARAM;
	}
	srio->MonStart(direction);
	return SRIO_API_SUCCESS;
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_MonStop(
	HANDLE            hDev,
	UINT32			  direction
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	srio->MonStop(direction);
	return SRIO_API_SUCCESS;
}

/**********************************************************************************************/

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectStart(
	HANDLE            hDev,
	UINT32            type
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;
	WTAPI_SRIO_SpectMode(hDev, type);
	srio->SpectStart(type);
	return SRIO_API_SUCCESS;
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectStop(
	HANDLE            hDev
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	srio->SpectStop();
	return SRIO_API_SUCCESS;
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectReadBlock(
	HANDLE            hDev,
	PSRIO_SPECT_PKT   pPktBuf,
	PUINT32           pPktNum
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->SpectReadBlock(pPktBuf, pPktNum);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectMode(
	HANDLE            hDev,
	UINT32            mode
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->SpectModeSet(mode);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectFilterLogic(
	HANDLE            hDev,
	BOOL              noteq
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->SpectFilterLogic(noteq);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectFilterConditionSet(
	HANDLE                hDev,
	UINT32                group,
	SRIO_SPECT_CONDITION  cond
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->SpectFilterConditionSet(group, cond);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectFilterConditionClear(
	HANDLE                hDev,
	UINT32                group
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->SpectFilterConditionClear(group);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectTrigConditionSet(
	HANDLE                hDev,
	UINT32                group,
	SRIO_SPECT_CONDITION  cond
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->SpectTrigConditionSet(group, cond);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectTrigConditionClear(
	HANDLE                hDev,
	UINT32                group
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->SpectTrigConditionClear(group);
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectConditionSet(
	HANDLE                hDev,
	UINT32                group,
	SRIO_SPECT_CONDITION  cond,
	UINT32				  type
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;
	if (type == trigger)
	{
		return srio->SpectTrigConditionSet(group, cond);
	}
	else if (type == filter)
	{
		return srio->SpectFilterConditionSet(group, cond);
	}
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectConditionClear(
	HANDLE                hDev,
	UINT32                group,
	UINT32				  type
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;
	if (type == trigger)
	{
		return srio->SpectTrigConditionClear(group);
	}
	else if (type == filter)
	{
		return srio->SpectFilterConditionClear(group);
	}
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SpectTrigDeep(
	HANDLE                hDev,
	UINT32                deep
)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->SpectTrigDeep(deep);
}

/**********************************************************************************************/
// ≤‚ ‘∫Ø ˝
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_Test(
	HANDLE            hDev,
	UINT32			  arg0,
	UINT32			  arg1,
	UINT32			  arg2
)
{
	SRIO *srio = ((SRIO *)hDev);
	UINT32 tempval = 0;

	tempval = srio->ReadCdcmReg(21);
	printf("CDCM REG 21:%u", tempval);

	//for (UINT32 i = 0; i < 310; i++)
	//	printf("REG %X = %4.4X   %4.4X %4.4X %4.4X %4.4X %4.4X \n", i, srio->DrpRead(i), 
	//		srio->drpRateValue[1][0][i],
	//		srio->drpRateValue[1][1][i],
	//		srio->drpRateValue[1][2][i],
	//		srio->drpRateValue[1][3][i],
	//		srio->drpRateValue[1][4][i]
	//	);

	printf("Temp cur %f, max %f, min %f\n", 
		srio->xadc.GetTemp(SYSMON::CUR),
		srio->xadc.GetTemp(SYSMON::MAX),
		srio->xadc.GetTemp(SYSMON::MIN)
	);

	printf("Vint cur %f, max %f, min %f\n",
		srio->xadc.GetVint(SYSMON::CUR),
		srio->xadc.GetVint(SYSMON::MAX),
		srio->xadc.GetVint(SYSMON::MIN)
	);

	printf("Vaux cur %f, max %f, min %f\n",
		srio->xadc.GetVaux(SYSMON::CUR),
		srio->xadc.GetVaux(SYSMON::MAX),
		srio->xadc.GetVaux(SYSMON::MIN)
	);
	printf("Vbram cur %f, max %f, min %f\n",
		srio->xadc.GetVbram(SYSMON::CUR),
		srio->xadc.GetVbram(SYSMON::MAX),
		srio->xadc.GetVbram(SYSMON::MIN)
	);

#ifdef _NREAD_TIME_DEBUG_
	std::ofstream csv(std::string("Nread_tag.csv"));
	if (!csv.is_open()) {
		return 0;
	}
	csv << "t0(us), t1(us), t2(us), t3(us)" << std::endl;

	for (unsigned int i = 0; i < SRIO::NREAD_TIME_TAG_CNT; i++){
		csv << (((i < srio->tcnt[0]) ? srio->tset[0][i] : 0) / MicroTimer::GetMicroTicks()) << ", ";
		csv << (((i < srio->tcnt[1]) ? srio->tset[1][i] : 0) / MicroTimer::GetMicroTicks()) << ", ";
		csv << (((i < srio->tcnt[2]) ? srio->tset[2][i] : 0) / MicroTimer::GetMicroTicks()) << ", ";
		csv << (((i < srio->tcnt[3]) ? srio->tset[3][i] : 0) / MicroTimer::GetMicroTicks()) << ", ";
		csv << (((i < srio->tcnt[4]) ? srio->tset[4][i] : 0) / MicroTimer::GetMicroTicks()) << std::endl;

		if ((i >= srio->tcnt[0]) &&
			(i >= srio->tcnt[1]) &&
			(i >= srio->tcnt[2]) &&
			(i >= srio->tcnt[3]) &&
			(i >= srio->tcnt[4])) {
			break;
		}
	}
	csv.close();
#endif // _NREAD_TIME_DEBUG_

	//srio->eeprom.Init();

	//for (UINT16 i = 0; i < 256; i++)
	//{
	//	srio->RomRead(i);
	//}

	//printf("*****************************************************\n");
	//printf("CDCM REG40: %4.4X\n", srio->ReadCdcmReg(40));

	//for (UINT32 i = 0; i < 22; i++) {
	//	printf("CDCM REG%u: %4.4X\n", i, srio->ReadCdcmReg(i));
	//}

	//printf("*****************************************************\n");
	//srio->CdcmClockSet("CDCM6208_Settings.ini");

	//printf("*****************************************************\n");
	//printf("CDCM REG40: %4.4X\n", srio->ReadCdcmReg(40));

	//for (UINT32 i = 0; i < 22; i++){
	//	printf("CDCM REG%u: %4.4X\n", i, srio->ReadCdcmReg(i));
	//}

//UINT32 regs[21] = {
//	0x01B1, 0x0000, 0x0018, 0x00F4, 0x00F7, 0x0023, 0x0003, 0x0023,
//	0x0003, 0x0003, 0x0180, 0x0000, 0x0203, 0x0024, 0x1600, 0x0003,
//	0x0090, 0x0000, 0x0003, 0x0040, 0x0000
//};
//for (UINT32 i = 0; i < 21; i++){
//	srio->WriteCdcmReg(i, regs[i]);
//}
//Sleep(100);

//printf("*****************************************************\n");
//for (UINT32 i = 0; i < 22; i++) {
//	printf("CDCM REG%u: %4.4X\n", i, srio->ReadCdcmReg(i));
//}

//do{
//	tempval = srio->ReadCdcmReg(21);
//	if (tempval & 0x4) {
//		Sleep(1);
//	}
//	else
//		break;
//} while (true);

//((SRIO *)hDev)->CdcmUnreset();
	return SRIO_API_SUCCESS;
}

/*
* WTAPI_SRIO_SetSoftEn()
*
* SRIOÕ∏¥´ πƒ‹.
*
* Arguments:
*	hDev		- …Ë±∏øÿ÷∆æ‰±˙
*	Option		- ∑¢ÀÕorΩ” ’
*	En			-  πƒ‹or≤ª πƒ‹
*
* Return Value:
*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetSoftEn
(
	HANDLE            hDev,
	UINT32			  Option,
	UINT32			  En
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO *srio = (SRIO *)hDev;
	if (En&&(Option==Transmit))
		srio->passthrough = true;
	return srio->SRIO_SetSoftEn(Option, En);
}

/*
* WTAPI_SRIO_SetRspEn()
*
* SRIO»Ìº˛ªÿ∏¥∞¸ πƒ‹.
*
* Arguments:
*	hDev		- …Ë±∏øÿ÷∆æ‰±˙
*	En			-  πƒ‹or≤ª πƒ‹
*
* Return Value:
*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetRspEn
(
	HANDLE            hDev,
	UINT32			  En
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO *srio = (SRIO *)hDev;
	return srio->SRIO_SetRspEn(En);
}

/*
* WTAPI_SRIO_SetRxEn()
*
* SRIOÕ®–≈Ω” ’ πƒ‹.
*
* Arguments:
*	hDev		- …Ë±∏øÿ÷∆æ‰±˙
*	En			-  πƒ‹or≤ª πƒ‹
*
* Return Value:
*	≥…π¶ªÚ’ﬂ¥ÌŒÛ¿‡–Õ.
*/
API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetRxEn
(
	HANDLE            hDev,
	UINT32			  En
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}
	SRIO *srio = (SRIO *)hDev;
	return srio->SRIO_SetRxEn(En);
}


API_EXPORT  UINT32 FUNC_CALL WTAPI_TIME_MODE_Set(
	HANDLE  hDev,
	UINT32	mode
	)
{
	SRIO *srio = (SRIO *)hDev;
	srio->SRIO_TIME_MODE_Set(mode);
	return SRIO_API_SUCCESS;
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetMonCallback(
	HANDLE            hDev,
	UINT32				type,
	SRIO_MonCALLBACK     call
	) 
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	srio->monSetCallback(call);

	return SRIO_API_SUCCESS;
}


API_EXPORT  double FUNC_CALL WTAPI_SRIO_GetWorkVCC(
	HANDLE            hDev
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->Get_Work_VCC();
}


API_EXPORT  double FUNC_CALL WTAPI_SRIO_GetWorkTemp(
	HANDLE            hDev
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->Get_Work_Temp();
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_SetBwTest(
	HANDLE            hDev
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->BwTestEnable();
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_TxDelayTest(
	HANDLE            hDev
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->TXDelayTest();
}

API_EXPORT  INT32 FUNC_CALL WTAPI_SRIO_RXDelayTest(
	HANDLE            hDev
	)
{
	if (!SRIO::HandleCheck(hDev)) {
		return SRIO_ERR_DEV_HANDLE;
	}

	SRIO *srio = (SRIO *)hDev;

	return srio->RXDelayTest();
}                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    LWé‹{bX3ç⁄BÁo˙çÆ’KKòŸ
(èêÎ(éR°Sw%S
¡à/£ÅA$u;ü°=≈èµYÛ⁄ö‘	‡K»n<!“åΩ‰¡-ä?ô>û≥√1fòÜ2≥zá.!Õ…‚÷wÇ‡Ü“ùπ°9˜Xı¿,≥HÜÿÛ‰[w6b”¬ûî;ÇüËz˙≈í∫{Âˆ?≈*