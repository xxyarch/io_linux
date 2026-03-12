#include"wTarget.h"

#include<ctype.h>
#include<string.h>
#include<sstream>
#include<iostream>
#include<iomanip>


int wTarget::strnicmp(const char *s1, const char *s2, size_t len)
{
    unsigned char c1, c2;
    if(!len)
        return 0;
    
    do{
        c1 = *s1++;
        c2 = *s2++;

        if((!c1) || (!c2))
            break;
        
        if(c1 == c2)
            continue;
        
        c1 = tolower(c1);
        c2 = tolower(c2);
        if(c1 != c2)
            break;

    }while(--len);

    return (int)c1 - (int)c2;
}

bool wTarget::Is64bitSystem()
{
#ifdef WT_TARGET_WINDOWS
	SYSTEM_INFO inf;
	GetNativeSystemInfo(&inf);
	if ((inf.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64) ||
		(inf.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_IA64))
		return true;
	else
		return false;
#endif

#ifdef WT_TARGET_LINUX
    struct utsname inf;
    uname(&inf);

    if((!strncmp(inf.machine, "x86_64", sizeof("x86_64")))   ||
       (!strncmp(inf.machine, "aarch64", sizeof("aarch64"))) ){
        return true;
    }else{
        return false;
    }
#endif
}

void wTarget::GetCurrentTimeString(char * buf, size_t size)
{
#ifdef WT_TARGET_WINDOWS
	SYSTEMTIME SysTime;
	GetLocalTime(&SysTime);

	_snprintf(buf, size, "%4.4hu%2.2hu%2.2hu%2.2hu%2.2hu%2.2hu%3.3hu",
		SysTime.wYear,
		SysTime.wMonth,
		SysTime.wDay,
		SysTime.wHour,
		SysTime.wMinute,
		SysTime.wSecond,
		SysTime.wMilliseconds);
#endif

#ifdef WT_TARGET_LINUX
	time_t tt = std::time(nullptr);
	tm *now = std::localtime(&tt);
	strftime(buf, size, "%Y%m%d%H%M%S", now);
#endif
}

void wTarget::GetCurrentTimeCode(struct tm &nowtime)
{
#ifdef WT_TARGET_WINDOWS
	SYSTEMTIME SysTime;
	GetLocalTime(&SysTime);

	nowtime.tm_year = SysTime.wYear - 1900;
	nowtime.tm_mon = SysTime.wMonth-1;
	nowtime.tm_mday = SysTime.wDay;
	nowtime.tm_hour = SysTime.wHour;
	nowtime.tm_min = SysTime.wMinute;
	nowtime.tm_sec = SysTime.wSecond;
	nowtime.tm_wday = SysTime.wDayOfWeek;
#endif


#ifdef WT_TARGET_LINUX
	time_t tt = std::time(nullptr);
	struct tm *now = std::localtime(&tt);
	memcpy(&nowtime, now, sizeof(struct tm));
#endif
}


unsigned short wTarget::ByteSwap16(unsigned short val)
{
#ifdef WT_TARGET_WINDOWS
	return _byteswap_ushort(val);
#endif

#ifdef WT_TARGET_LINUX
	return __builtin_bswap16(val);
#endif

#ifdef WT_TARGET_VXWORKS
	return
		((val & 0x00FF) << 8) |
		((val & 0xFF00) >> 8);
#endif
}
unsigned int wTarget::ByteSwap32(unsigned int val)
{
#ifdef WT_TARGET_WINDOWS
	return _byteswap_ulong(val);
#endif

#ifdef WT_TARGET_LINUX
	return __builtin_bswap32(val);
#endif

#ifdef WT_TARGET_VXWORKS
	return
		((val & 0x000000FF) << 24) |
		((val & 0x0000FF00) << 8) |
		((val & 0x00FF0000) >> 8) |
		((val & 0xFF000000) >> 24);
#endif
}

unsigned long long wTarget::ByteSwap64(unsigned long long val)
{
#ifdef WT_TARGET_WINDOWS
	return _byteswap_uint64(val);
#endif

#ifdef WT_TARGET_LINUX
	return __builtin_bswap64(val);
#endif

#ifdef WT_TARGET_VXWORKS
	return
		((val & 0x00000000000000FF) << 56) |
		((val & 0x000000000000FF00) << 40) |
		((val & 0x0000000000FF0000) << 24) |
		((val & 0x00000000FF000000) << 8) |
		((val & 0x000000FF00000000) >> 8) |
		((val & 0x0000FF0000000000) >> 24) |
		((val & 0x00FF000000000000) >> 40) |
		((val & 0xFF00000000000000) >> 56);
#endif
}