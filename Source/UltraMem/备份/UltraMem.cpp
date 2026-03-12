#pragma once

#include <string.h>
#include <stdlib.h>
#include"UltraMem.h"

UltraMem::UltraMem()
{
	this->table = new char *[TAB1_SIZE];
	memset(table, 0, sizeof(void *)*TAB1_SIZE);
}

UltraMem::~UltraMem()
{
	for (size_t i = 0; i < TAB1_SIZE; i++){
		if (table[i]) {
			free(table[i]);
			table[i] = nullptr;
		}
	}
	delete this->table;
}

bool UltraMem::memcpy_in(UltraAddr _Dst, void const* _Src, size_t _Size)
{
	UltraAddr addr_end = (_Dst + _Size - 1);
	if ((addr_end > ADDR_MASK) || (_Dst > ADDR_MASK))
		return false;

	if (_Size == 0) {
		return true;
	}

	size_t page_idx_start = _Dst >> PAGE_WIDTH;
	size_t page_idx_end = addr_end >> PAGE_WIDTH;

	size_t page_off_start = _Dst     & ((1 << PAGE_WIDTH) - 1);
	size_t page_off_end   = addr_end & ((1 << PAGE_WIDTH) - 1);

	char * dst_ptr;
	char * src_ptr = (char *)_Src;
	size_t copy_size;
	for (size_t idx = page_idx_start; idx <= page_idx_end; idx += 1){
		if (this->table[idx] == nullptr) {
			this->table[idx] = (char *)malloc(PAGE_SIZE);
			if (this->table[idx] == nullptr) {
				return false;
			}
		}

		copy_size = (idx == page_idx_end) ? (page_off_end + 1) : PAGE_SIZE;

		if (idx == page_idx_start) {
			dst_ptr = this->table[idx] + page_off_start;
			copy_size -= page_off_start;
		}
		else {
			dst_ptr = this->table[idx];
		}

		memcpy(dst_ptr, src_ptr, copy_size);
		src_ptr += copy_size;
	}

	return true;
}

bool UltraMem::memcpy_out(void* _Dst, UltraAddr const _Src, size_t _Size)
{
	UltraAddr addr_end = (_Src + _Size - 1);
	if ((addr_end > ADDR_MASK) || (_Src > ADDR_MASK))
		return false;

	if (_Size == 0) {
		return true;
	}

	size_t page_idx_start = _Src >> PAGE_WIDTH;
	size_t page_idx_end = addr_end >> PAGE_WIDTH;

	size_t page_off_start = _Src & ((1 << PAGE_WIDTH) - 1);
	size_t page_off_end = addr_end & ((1 << PAGE_WIDTH) - 1);

	char * src_ptr;
	char * dst_ptr = (char *)_Dst;
	size_t copy_size;
	for (size_t idx = page_idx_start; idx <= page_idx_end; idx += 1) {

		copy_size = (idx == page_idx_end) ? (page_off_end+1) : PAGE_SIZE;

		if (idx == page_idx_start) {
			src_ptr = this->table[idx] + page_off_start;
			copy_size -= page_off_start;
		}
		else {
			src_ptr = this->table[idx];
		}

		if (this->table[idx] == nullptr)
			memset(dst_ptr, 0, copy_size);
		else
			memcpy(dst_ptr, src_ptr, copy_size);
		dst_ptr += copy_size;
	}

	return true;
}

