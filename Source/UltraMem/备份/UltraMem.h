#pragma once

typedef unsigned long long  UltraAddr;

class UltraMem
{
	/*
	  1，要支持多ID仿真，将地址位宽调整为50位，高16位为TargetID，低34位为SRIO地址空间；
	  2，将单级页表调整为三级页表，页表大小为8KB，页表位宽为10bit；
	*/
	static const size_t ADDR_WIDTH = 34;  // 地址总位宽
	static const size_t TAB1_WIDTH = 19;  // 一级页表对应位宽
	static const size_t PAGE_WIDTH = 15;  // 页对应位宽

	static const UltraAddr ADDR_MASK = (1ULL << ADDR_WIDTH) - 1;
	static const size_t    TAB1_SIZE = 1ULL << TAB1_WIDTH;
	static const size_t    PAGE_SIZE = 1ULL << PAGE_WIDTH;

public:
	UltraMem();
	~UltraMem();

	bool memcpy_in(UltraAddr _Dst, void const* _Src, size_t _Size);
	bool memcpy_out(void* _Dst, UltraAddr const _Src, size_t _Size);

private:
	// 32KB*512K
	char ** table;
};
