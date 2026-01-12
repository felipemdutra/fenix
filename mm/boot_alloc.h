#ifndef BOOT_ALLOC_H
#define BOOT_ALLOC_H

#define BOOTALLOC_LIMIT 0x100000

#include <stdint.h>
#include <stddef.h>

/**
 * init_bootmemm() - initializes the boot memory manager
 * @mmap_addr: the memory map's physical address
 * @mmap_len: the memory map's length
 */
void init_bootmemm(uint32_t mmap_addr, uint32_t mmap_len);

/**
 * bootmem_alloc() - allocates n contiguous bytes
 * @n: size in bytes to allocate
 *
 * If the allocator can't provide the requested amount of bytes, it will panic
 * the whole kernel, because it's just a simple post boot allocator used for
 * simple operations, such as the bitmaps for the PMM.
 *
 * If n is 0, a NULL pointer is returned.
 */
void *bootmem_alloc(size_t n);

#endif

