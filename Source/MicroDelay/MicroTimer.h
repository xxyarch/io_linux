#pragma once

#include"../Target/wTarget.h"

namespace MicroTimer
{
	void     MicroDelay(UINT32 usDelay);
	UINT64   GetMicroTicks();
	UINT64   GetMiliTicks();

	UINT64   TimerSet(UINT32 usDelay);
	BOOL     TimerCheck(UINT64 timerCounter);
};

