// 
// 跨平台函数处理

#ifndef _WT_TARGET_LIBRARY_H_
#define _WT_TARGET_LIBRARY_H_

#if defined(_WIN32) || defined(WIN32)
#include <windows.h>
#include <time.h>

#define  WT_CCONV  __stdcall
#define  WT_TARGET_WINDOWS
#endif

#if defined(__linux)
// 类型定义
typedef unsigned char       UINT8, *PUINT8;
typedef          char       INT8, *PINT8;
typedef unsigned short      UINT16, *PUINT16;
typedef          short      INT16, *PINT16;
typedef unsigned int        UINT32, *PUINT32;
typedef          int        INT32, *PINT32;
typedef unsigned long long  UINT64, *PUINT64;
typedef          long long  INT64, *PINT64;
typedef void				VOID, *PVOID;

typedef union _ULARG_INTEGER
{
	struct {
		UINT32 LowPart;
		UINT32 HighPart;
	};
	UINT64 QuadPart;
}ULARGE_INTEGER, *PULARGE_INTEGER;

typedef void   *HANDLE;
typedef HANDLE *PHANDLE;

typedef int                 BOOL;

#ifndef FALSE
#define FALSE               0
#endif

#ifndef TRUE
#define TRUE                1
#endif

#define  WT_CCONV  
#define  WT_TARGET_LINUX

#endif

#if defined(VXWORKS)
#define  WT_CCONV  
#define  WT_TARGET_VXWORKS
#endif

#if defined(WT_TARGET_LINUX)
#include<unistd.h>
#include<sys/time.h>
#include<sys/types.h>
#include<sys/file.h>
#include<sys/stat.h>
#include<sys/utsname.h>
#include<fcntl.h>
#include<pthread.h>
#include<arpa/inet.h>
#include<endian.h>
#include<linux/limits.h>

#ifndef MAX_PATH
#define MAX_PATH   PATH_MAX
#endif

#ifndef INFINITE
#define INFINITE   0xFFFFFFFF
#endif

typedef  int errno_t;
typedef  unsigned long  ULONG_PTR;

#define fopen_s(pFile, filename, mode)  (((*(pFile)) = fopen((filename), (mode)))==NULL)
#define strcpy_s(s1, n, s2)  strncpy((s1), (s2), (n))
#define htonll htobe64 

#endif

// 所有比较用std::min，std::max，禁止用宏定义替换
#ifdef max
#undef max
#endif

#ifdef min
#undef min
#endif

namespace wTarget
{
    int  strnicmp(const char *s1, const char *s2, size_t len);
    bool Is64bitSystem();
	void GetCurrentTimeString(char * buf, size_t size);
	void GetCurrentTimeCode(struct tm &tt);

	// 字节序转换函数
	unsigned short ByteSwap16(unsigned short val);
	unsigned int ByteSwap32(unsigned int val);
	unsigned long long ByteSwap64(unsigned long long val);
}

#endif