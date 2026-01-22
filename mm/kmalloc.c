#include <kernel/kpanic.h>
#include "paging.h"
#include "kmalloc.h"
#include "page_alloc.h"

#ifndef FORCE_INLINE
#define FORCE_INLINE inline __attribute__((always_inline))
#endif

#ifndef KVIRTUAL_OFFSET
#define KVIRTUAL_OFFSET 0xC0000000
#endif

#define HEAP_START	0xC0800000
#define HEAP_SIZE	0x01000000
#define HEAP_END	(HEAP_START + HEAP_SIZE)
#define NUMSIZES        10	/* number of different sizes of buckets */
#define NUMPGTABLES	4	/* 4 tables cover exactly 16 MiB */

extern uintptr_t kpgd[1024];

struct free_block {
	struct free_block *next;
};

/**
 * struct heap_struct - heap structure
 * @free: array of linked list heads
 * @tables: page tables covering the entirety of the heap
 * @next: pointer to next unmapped virtual address owned by the heap
 * @sizes: array of possible sizes for a block
 */
struct heap_struct {
	struct free_block *free[NUMSIZES];
	struct page_table tables[NUMPGTABLES];
	void *next;
	size_t sizes[NUMSIZES];
};

static struct heap_struct heap = {0};

static size_t __log2(uint32_t x)
{
	size_t ret = 0;

	if (x >> 16) {
		ret += 16;
		x >>= 16;
	}

	if (x >> 8) {
		ret += 8;
		x >>= 8;
	}

	if (x >> 4) {
		ret += 4;
		x >>= 4;
	}

	if (x >> 2) {
		ret += 2;
		x >>= 2;
	}

	if (x >> 1) {
		ret += 1;
		x >>= 1;
	}

	return ret;
}

static FORCE_INLINE size_t round_to_nearest_pow_of_2(size_t x)
{
	x--;
	x |= x >> 1;
	x |= x >> 2;
	x |= x >> 4;
	x |= x >> 8;
	x |= x >> 16;
	x++;
	return x;
}

static int _map_page(void *addr, void *page)
{
	if (!addr || !page)
		return -1;

	size_t pdi = ((uintptr_t)heap.next >> 22) & 0x3FF;
	size_t pti = ((uintptr_t)heap.next >> 12) & 0x3FF;

	/* get the real virtual address of the table */
	struct page_table *table =
		(struct page_table*)((kpgd[pdi] & ~0xFFF) + KVIRTUAL_OFFSET);

	table->pages[pti] = (uintptr_t)page | 0x003;

	__flush_tlb();

	return 0;
}

void init_heap()
{
	heap.next = (void*)HEAP_START;	

	for (int i = 3; i < NUMSIZES; ++i)
		heap.sizes[i] = 1 << i; /* list starts at 8 */

	/* initialize page directory entries for our heap */
	size_t pdi = (HEAP_START >> 22) & 0x3FF;
	for (size_t i = 0; i < 4; ++i, ++pdi)
		kpgd[pdi] = ((uintptr_t)&heap.tables[i] - KVIRTUAL_OFFSET)
			| 0x003;
}

void *kmalloc(size_t size)
{
	size = (size < 8) ? 8 : round_to_nearest_pow_of_2(size);

	if (size > 4096)
		return NULL;

	size_t blocksize = __log2((uint32_t)size);

	if (heap.free[blocksize]) {
		/* pop from linked list and return */
		struct free_block *ret = heap.free[blocksize];
		heap.free[blocksize] = ret->next;
		ret->next = NULL;
		return (void*)ret;
	}

	/* No blocks of size i, allocate a new physical page and map it */
	
	if ((uintptr_t)heap.next >= HEAP_END)
		return NULL;

	void *newpage = alloc_pages(0);
	if (!newpage)
		return NULL;

	if (_map_page(heap.next, newpage) < 0)
		return NULL;

	void *addr = heap.next;
	heap.next = (uint8_t*)heap.next + 4096;

	/* Now we can divide the new mapped page to equal block sizes */
	size_t blocks_per_page = PAGESIZE / (size + sizeof(uint32_t));

	/*
	 * We do size + sizeof(uint32_t) because we need space for the returned
	 * address's metadata (which is just it's size bucket)
	 */
	for (size_t i = 0; i < blocks_per_page; i += size + sizeof(uint32_t)) {
		/* write the header */
		*((uint32_t*)((uint8_t*)addr + i)) = blocksize;

		struct free_block *block = (struct free_block*)((uint8_t*)addr
				+ i + sizeof(uint32_t));

		block->next =
			(heap.free[blocksize]) ? heap.free[blocksize] : NULL;

		/* list already points past header */
		heap.free[blocksize] = block;
	}

	struct free_block *ret = heap.free[blocksize];
	heap.free[blocksize] = ret->next;
	ret->next = NULL;

	return (void*)ret;
}

void kfree(void *ptr)
{
	if (!ptr)
		return;

	/* get the block's bucket in it's header */
	uint32_t bucket = *(uint32_t*)((uintptr_t)ptr - sizeof(uint32_t));

	struct free_block *block = (struct free_block*)ptr;

	/* return block to the free list */
	block->next = heap.free[bucket];
	heap.free[bucket] = block;
}

