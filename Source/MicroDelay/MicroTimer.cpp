#include "MicroTimer.h"

#ifdef WT_TARGET_WINDOWS
#pragma optimize("", off)
#endif

UINT64 MicroTimer::GetMicroTicks() 
{
#ifdef WT_TARGET_WINDOWS
	LONGLONG       usTicks;
	LARGE_INTEGER  freq;
	QueryPerformanceFrequency(&freq);
	usTicks = freq.QuadPart / 1000000;
	if (usTicks == 0)
		usTicks = 1;
	return usTicks;
#endif

#ifdef WT_TARGET_LINUX
    return 1;
#endif
}

UINT64  MicroTimer::GetMiliTicks()
{ 
#ifdef WT_TARGET_WINDOWS
	LONGLONG       msTicks;
	LARGE_INTEGER  freq;
	QueryPerformanceFrequency(&freq);
	msTicks = freq.QuadPart / 1000;
	if (msTicks == 0)
		msTicks = 1;
	return msTicks; 
#endif

#ifdef WT_TARGET_LINUX
    return 1000;
#endif
}

void MicroTimer::MicroDelay(UINT32 usDelay) {

#ifdef WT_TARGET_WINDOWS
	LARGE_INTEGER  tickCurrent;
	LONGLONG       tickEnd;

    if(usDelay>=1000){
        Sleep(usDelay/1000);
        return;
    }

	QueryPerformanceCounter(&tickCurrent);
	tickEnd = tickCurrent.QuadPart + (GetMicroTicks() * usDelay);

	while (true) {
		QueryPerformanceCounter(&tickCurrent);
		if (tickCurrent.QuadPart > tickEnd)
			break;
	}
#endif

#ifdef WT_TARGET_LINUX
    usleep(usDelay);
#endif

}

UINT64 MicroTimer::TimerSet(UINT32 usDelay)
{
#ifdef WT_TARGET_WINDOWS
	LARGE_INTEGER  tickCurrent;
	QueryPerformanceCounter(&tickCurrent);

	return tickCurrent.QuadPart + (GetMicroTicks() * usDelay);
#endif

#ifdef WT_TARGET_LINUX
    struct timeval curTag;
    gettimeofday(&curTag, NULL);
    UINT64 usTag = (curTag.tv_sec*1000000ULL)+curTag.tv_usec + usDelay;
    return usTag;
#endif
}

BOOL     MicroTimer::TimerCheck(UINT64 timerCounter)
{
#ifdef WT_TARGET_WINDOWS
	LARGE_INTEGER  tickCurrent;
	QueryPerformanceCounter(&tickCurrent);

	if ((UINT64)(tickCurrent.QuadPart) >= timerCounter)
		return TRUE;
	else
		return FALSE;
#endif

#ifdef WT_TARGET_LINUX
    struct timeval curTag;
    gettimeofday(&curTag, NULL);
    UINT64 usTag = (curTag.tv_sec*1000000ULL)+curTag.tv_usec;

    if(usTag >= timerCounter)
        return TRUE;
	else
		return FALSE;
#endif
}

#ifdef WT_TARGET_WINDOWS
#pragma optimize("", on)
#endif