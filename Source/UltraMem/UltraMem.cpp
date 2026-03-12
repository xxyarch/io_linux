#pragma once

#include <string.h>
#include <stdlib.h>
#include"UltraMem.h"

UltraMem::UltraMem()
{
	this->table = (char ****)malloc(TABLE_SIZE * sizeof(void *));
	memset(table, 0, sizeof(void *)*TABLE_SIZE);
}

UltraMem::~UltraMem()
{
	if (table) {
		for (size_t i = 0; i < TABLE_SIZE; i++) {
			if (table[i]) {
				for (size_t j = 0; j < TABLE_SIZE; j++){
					if (table[i][j]) {
						for (size_t k = 0; k < TABLE_SIZE; k++){
							if (table[i][j][k]) {
								free(table[i][j][k]);
								table[i][j][k] = nullptr;
							}
						}
						free(table[i][j]);
						table[i][j] = nullptr;
					}
				}
				free(table[i]);
				table[i] = nullptr;
			}
		}
		free(this->table);
		this->table = nullptr;
	}
}

bool UltraMem::memcpy_in(UltraAddr _Dst, void const* _Src, size_t _Size)
{
	UltraAddr addr_end = (_Dst + _Size - 1);
	if ((addr_end > ADDR_MASK) || (_Dst > ADDR_MASK))
		return false;

	if (_Size == 0) {
		return true;
	}

	UltraAddr page_idx_start = _Dst >> PAGE_WIDTH;
	UltraAddr page_idx_end = addr_end >> PAGE_WIDTH;

	UltraAddr page_off_start = _Dst     & PAGE_MASK;
	UltraAddr page_off_end   = addr_end & PAGE_MASK;

	char * dst_ptr;
	char * src_ptr = (char *)_Src;
	UltraAddr copy_size;
	for (UltraAddr idx = page_idx_start; idx <= page_idx_end; idx += 1) {
		UltraAddr sidx[3] = {
			(idx >> (TABLE_WIDTH * 2))&TABLE_MASK,
			(idx >> (TABLE_WIDTH * 1))&TABLE_MASK,
			(idx >> (TABLE_WIDTH * 0))&TABLE_MASK
		};

		if (table == nullptr) {
			this->table = (char ****)malloc(TABLE_SIZE * sizeof(void *));
			if (table == nullptr)
				return false;
			memset(table, 0, TABLE_SIZE * sizeof(void *));
		}

		if (this->table[sidx[0]] == nullptr) {
			this->table[sidx[0]] = (char ***)malloc(TABLE_SIZE * sizeof(void *));
			if (this->table[sidx[0]] == nullptr) {
				return false;
			}
			memset(table[sidx[0]], 0, TABLE_SIZE * sizeof(void *));
		}

		if (this->table[sidx[0]][sidx[1]] == nullptr) {
			this->table[sidx[0]][sidx[1]] = (char **)malloc(TABLE_SIZE * sizeof(void *));
			if (this->table[sidx[0]][sidx[1]] == nullptr) {
				return false;
			}
			memset(table[sidx[0]][sidx[1]], 0, TABLE_SIZE * sizeof(void *));
		}

		if (this->table[sidx[0]][sidx[1]][sidx[2]] == nullptr) {
			this->table[sidx[0]][sidx[1]][sidx[2]] = (char *)malloc(PAGE_SIZE);
			if (this->table[sidx[0]][sidx[1]][sidx[2]] == nullptr) {
				return false;
			}
			memset(table[sidx[0]][sidx[1]][sidx[2]], 0, PAGE_SIZE);
		}

		copy_size = (idx == page_idx_end) ? (page_off_end + 1) : PAGE_SIZE;

		if (idx == page_idx_start) {
			dst_ptr = this->table[sidx[0]][sidx[1]][sidx[2]] + page_off_start;
			copy_size -= page_off_start;
		}
		else {
			dst_ptr = this->table[sidx[0]][sidx[1]][sidx[2]];
		}

		memcpy(dst_ptr, src_ptr, (size_t)copy_size);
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

	UltraAddr page_idx_start = _Src >> PAGE_WIDTH;
	UltraAddr page_idx_end = addr_end >> PAGE_WIDTH;

	UltraAddr page_off_start = _Src & PAGE_MASK;
	UltraAddr page_off_end = addr_end & PAGE_MASK;

	char * src_ptr;
	char * dst_ptr = (char *)_Dst;
	UltraAddr copy_size;
	for (UltraAddr idx = page_idx_start; idx <= page_idx_end; idx += 1) {
		UltraAddr sidx[3] = {
			(idx >> (TABLE_WIDTH * 2))&TABLE_MASK,
			(idx >> (TABLE_WIDTH * 1))&TABLE_MASK,
			(idx >> (TABLE_WIDTH * 0))&TABLE_MASK
		};


		copy_size = (idx == page_idx_end) ? (page_off_end + 1) : PAGE_SIZE;
		copy_size -= ((idx == page_idx_start) ? page_off_start : 0);

		if ((this->table == nullptr) ||
			(this->table[sidx[0]] == nullptr) ||
			(this->table[sidx[0]][sidx[1]] == nullptr) ||
			(this->table[sidx[0]][sidx[1]][sidx[2]] == nullptr)
			) {
			memset(dst_ptr, 0, (size_t)copy_size);
		}
		else {
			src_ptr = this->table[sidx[0]][sidx[1]][sidx[2]];
			src_ptr += (idx == page_idx_start) ? page_off_start : 0;
			memcpy(dst_ptr, src_ptr, (size_t)copy_size);
		}

		dst_ptr += copy_size;
	}

	return true;
}

