#ifndef BOOTMEM_H
#define BOOTMEM_H

#include <stdint.h>
#include <stddef.h>

struct bump_alloc {
	void *addr;
	uintptr_t base;
	size_t size;
};

/**
 * init_bootmem() - initializes the boot memory bump-allocator
 * @mmap_addr: the memory map's physical address
 * @mmap_len: the memory map's length
 */
void init_bootmem(uint32_t mmap_addr, uint32_t mmap_len);

void *bootmem_alloc(size_t size, size_t align);

#endif

