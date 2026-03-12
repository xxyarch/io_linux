#include"SysMutex.h"
#include<stdio.h>
#include<stdlib.h>
#include"../MicroDelay/MicroTimer.h"
#include<vector>

SysMutex::SysMutex(const char *name)
{
#ifdef WT_TARGET_WINDOWS
    this->hmtx = NULL;
#endif

#ifdef WT_TARGET_LINUX
    this->fd = -1;
#endif
}

SysMutex::~SysMutex()
{
#ifdef WT_TARGET_WINDOWS
	if (this->hmtx != NULL) {
		this->unlock();
		CloseHandle(this->hmtx);
	}
#endif

#ifdef WT_TARGET_LINUX
	if (this->fd != -1) {
		this->unlock();
		close(this->fd);
	}
#endif
}

SysMutex * SysMutex::create(const char *name)
{
    SysMutex * mutex = new(std::nothrow) SysMutex(name);
    if(mutex == nullptr)
        return mutex;

#ifdef WT_TARGET_WINDOWS
    mutex->hmtx = CreateMutexA(NULL, FALSE, name);
    if(mutex->hmtx == nullptr){
        delete mutex;
        mutex = nullptr;
    }
#endif

#ifdef WT_TARGET_LINUX
    char fileName[PATH_MAX];
    sprintf(fileName, "/tmp/%s", name);

    // 文件不存在判断，在ARM64下带O_CREAT属性如果文件存在会失败
    if(access(fileName, F_OK) != 0){ 
        mutex->fd = open(fileName, O_WRONLY|O_CREAT, 0666);
    }else{
        mutex->fd = open(fileName, O_WRONLY, 0666);
    }
    if(mutex->fd == -1){
        delete mutex;
        mutex = nullptr;
    }
#endif
    return mutex;
}

 BOOL SysMutex::lock(UINT32 ustime)
 {
#ifdef WT_TARGET_WINDOWS
    return (WAIT_OBJECT_0 == WaitForSingleObject(this->hmtx, (ustime==INFINITE)?INFINITE:ustime/1000));
#endif

#ifdef WT_TARGET_LINUX
    int ret;
    UINT64 timer = 0;
    struct flock lock;
    lock.l_type = F_WRLCK;
    lock.l_start = 0;
    lock.l_whence = SEEK_SET;
    lock.l_len = 0;
    lock.l_pid = getpid();

    if(ustime==0xFFFFFFFFU){
        ret = fcntl(fd, F_SETLKW, &lock);
        if(ret == -1)
            return false;
        else
            return true;
    }else{
        timer = MicroTimer::TimerSet(ustime);
        ret = fcntl(fd, F_SETLK, &lock);
        while (-1 == ret){
            if(MicroTimer::TimerCheck(timer))
                break;
            MicroTimer::MicroDelay(10);
            ret = fcntl(fd, F_SETLK, &lock);
        }
        if(ret == -1)
            return false;
        else
            return true;
    }
#endif
 }


 VOID SysMutex::unlock()
 {
#ifdef WT_TARGET_WINDOWS
    ReleaseMutex(this->hmtx);
#endif

#ifdef WT_TARGET_LINUX
    struct flock lock;
    lock.l_type = F_UNLCK;
    lock.l_start = 0;
    lock.l_whence = SEEK_SET;
    lock.l_len = 0;
    lock.l_pid = getpid();

    fcntl(fd, F_SETLK, &lock);
#endif
 }

