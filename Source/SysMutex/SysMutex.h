
#ifndef _WT_SYS_MUTEX_H_
#define _WT_SYS_MUTEX_H_
#include"../Target/wTarget.h"


// 进程间互斥锁
class SysMutex
{
private:
    SysMutex(const char *name);
public:
    ~SysMutex();
    
public:
    static SysMutex * create(const char *name);        // 检查错误状态
    BOOL   lock(UINT32 ustime);
    VOID   unlock();

private:
#ifdef WT_TARGET_WINDOWS
    HANDLE     hmtx;
#endif
#ifdef WT_TARGET_LINUX
    int        fd;
#endif

    
    
};


#endif