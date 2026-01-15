#ifndef PAGE_ALLOC_H
#define PAGE_ALLOC_H

#include <stdint.h>

#define MAXORDER 10   // biggest a block can be is 2^MAXORDER
#define PAGESIZE 4096 // page size in bytes

typedef uintptr_t phys_addr_t;

/**
 * init_pmm() - initializes the Physical Memory Manager subsystem
 * @mmap_addr: address to a memory map provided by the multiboot info structure
 * @mmap_len: length of the memory map provided by the multiboot info structure
 *
 * Initializes the PMM by marking the usable memory regions as free in an array
 * of linked list heads, representing blocks of free memory.
 */
void init_pmm(phys_addr_t mmap_addr, uint32_t mmap_len);

/**
 * alloc_pages() - allocates 2^order contiguous physical pages
 * @order: magnitude of the size of the block to allocate
 *
 * The caller is expected to have called pmm_init() before calling this
 * function. If not, behaviour is undefined.
 */
void *alloc_pages(uint32_t order);

// TODO
/**
 * free_pages() - marks a contiguous number of pages as free
 * @page: a pointer to the first page to free
 * @order: 
 */
void free_pages(void *page, uint32_t order);

#endif

