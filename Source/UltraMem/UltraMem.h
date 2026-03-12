#pragma once

typedef unsigned long long  UltraAddr;

class UltraMem
{
	/*
	  1，要支持多ID仿真，将地址位宽调整为50位，高16位为TargetID，低34位为SRIO地址空间；
	  2，将单级页表调整为三级页表，页表大小为4K个地址；
	  3，页表位宽为14位，大小为16KB；
	*/
	static const size_t    ADDR_WIDTH  = 50;   // 地址总位宽
	static const size_t    TABLE_WIDTH = 13;   // 页表对应位宽
	static const size_t    PAGE_WIDTH  = 14;   // 页对应位宽

	static const size_t    TABLE_SIZE = (1ULL << TABLE_WIDTH);
	static const size_t    PAGE_SIZE = (1ULL  << PAGE_WIDTH);

	static const UltraAddr ADDR_MASK = ((1ULL << ADDR_WIDTH) - 1);
	static const size_t    TABLE_MASK = ((1ULL << TABLE_WIDTH) - 1);
	static const size_t    PAGE_MASK = ((1ULL << PAGE_WIDTH) - 1);

public:
	UltraMem();
	~UltraMem();

	bool memcpy_in(UltraAddr _Dst, void const* _Src, size_t _Size);
	bool memcpy_out(void* _Dst, UltraAddr const _Src, size_t _Size);

private:
	// 32KB*512K
	char **** table;
};
