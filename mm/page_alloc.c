#include <drivers/vga/vga.h>
#include <libc/string.h>
#include <stdbool.h>
#include "page_alloc.h"
#include "mmap_entry.h"

#define REGION_USABLE    1
#define PRESENT_WRITABLE 0x003

#define reload_cr3() do { \
	uint32_t tmp; \
	__asm__ volatile("mov %%cr3, %0; mov %0, %%cr3" : "=r"(tmp) :: "memory"); \
} while (0)

#define ALIGNU(addr, a) \
	((typeof(addr))(((uintptr_t)(addr) + (a) - 1) & ~((uintptr_t)(a) - 1)))

#define ALIGND(addr, a) \
	((typeof(addr))((uintptr_t)(addr) & ~((uintptr_t)(a) - 1)))

#define KVIRTUAL_OFFSET 0xC0000000

extern char KVIRTUAL_END[];

#define KPHYS_END ((uint32_t)KVIRTUAL_END - KVIRTUAL_OFFSET)

/**
 * struct free_block - a free block node
 * @nxt: a pointer to the physical address of the next free block
 */
struct free_block {
	struct free_block *nxt;
};

struct page_alloc {
	struct free_block *free[MAXORDER + 1];
};

extern uint32_t boot_page_dir[1024];               // defined in boot.asm
static uint32_t page_table[1024] __attribute__((aligned(4096))) = {0};

// This is a very specific virtual address, chosen because it's position in the
// page table is entry 0, and in the page directory is the last entry
static const uintptr_t TEMP_MAP_ADDR = 0xFFC00000;

static struct page_alloc allocator = {0};

/**
 * temp_map() - maps the physical address `phys` to virtual address
 * TEMP_MAP_ADDR
 */
static void temp_map(phys_addr_t addr)
{
	uint32_t pti = (TEMP_MAP_ADDR >> 12) & 0x3FF;
	uint32_t entry = addr | 0x003;

	page_table[pti] = entry;
	reload_cr3();
}

static uint32_t find_max_order(uint32_t npages)
{
	uint32_t order = 0;
	uint32_t val;

	while (order < MAXORDER) {
		val = 1 << order;
		if (val >= npages)
			break;
		order++;
	}

	return (order == 0) ? 0 : order - 1;
}

static void add_region(phys_addr_t base, size_t len)
{
	size_t npages = len / PAGESIZE;
	uintptr_t blockaddr = TEMP_MAP_ADDR;
	phys_addr_t blockphysaddr = base;

	while (npages > 0) {
		uint32_t order = find_max_order(npages);		
		uint32_t n_usedpages = 1 << order;

		// map to virtual address 0xFFC00000
		temp_map(blockphysaddr);
		// access it through the virtual address we just mapped
		struct free_block *blk = (struct free_block*)blockaddr;

		// now we can dereference the virtual address
		blk->nxt = allocator.free[order];

		// store the physical address of the block
		allocator.free[order] = (struct free_block*)blockphysaddr;

		npages        -= n_usedpages;
		blockphysaddr += n_usedpages * PAGESIZE;
	}
}

static bool is_block_free(phys_addr_t addr, uint32_t order)
{
	if (!addr)
		return false;

	if (order > MAXORDER)
		return false;

	phys_addr_t cur = (phys_addr_t)allocator.free[order];
	while (cur) {
		if (cur == addr)
			return true;
		temp_map(cur);
		struct free_block *curblk = (struct free_block*)TEMP_MAP_ADDR;
		cur = (phys_addr_t)curblk->nxt;
	}

	return false;
}

static void remove_from_freelist(phys_addr_t addr, uint32_t order)
{
	if (order > MAXORDER)
		return;

	if (!addr)
		return;

	phys_addr_t cur  = (phys_addr_t)allocator.free[order];
	phys_addr_t prev = 0;

	struct free_block *tmp = (struct free_block*)TEMP_MAP_ADDR;

	while (cur) {
		if (addr != cur) {
			prev = cur;
			temp_map(cur);
			cur = tmp->nxt;
			continue;
		}

		if (prev) {
			temp_map(cur);
			phys_addr_t cur_nxt = tmp->nxt;
			temp_map(prev);
			tmp->nxt = cur_nxt;
		} else {
			temp_map(cur);
			allocator.free[order] = tmp->nxt;
		}

		break;
	}
}

void init_pmm(phys_addr_t mmap_addr, uint32_t mmap_len)
{
	const uint32_t pdi = (TEMP_MAP_ADDR >> 22) & 0x3FF;
	boot_page_dir[pdi] = ((uint32_t)page_table - KVIRTUAL_OFFSET) | 0x003;
	uint8_t *cur = (uint8_t*)(mmap_addr + KVIRTUAL_OFFSET);
	uint8_t *end = cur + mmap_len;

	while (cur + sizeof(uint32_t) < end) {
		struct mmap_entry *entry = (struct mmap_entry*)cur;
		size_t totalb = sizeof(uint32_t) + entry->size;

		if (cur + totalb > end)
			break; // we've reached the end of the mmap
		if (entry->size < sizeof(struct mmap_entry) - sizeof(uint32_t))
			goto skip_entry; // malformed entry
		if (entry->type != REGION_USABLE)
			goto skip_entry;

		// align region start and end to page boundaries
		uintptr_t rbase = ALIGNU(entry->addr, PAGESIZE);
		uintptr_t rend  = ALIGND(entry->addr + entry->len, PAGESIZE);

		if (rend < KPHYS_END)
			goto skip_entry;
		if (rbase < KPHYS_END)
			// must be page aligned
			rbase = ALIGNU(KPHYS_END, PAGESIZE);

		size_t rlen = rend - rbase;
		
		if (rlen < PAGESIZE)
			goto skip_entry;

		add_region(rbase, rlen);

skip_entry:
		cur += totalb;
	}
}

void *alloc_pages(uint32_t order)
{
	if (order > MAXORDER)
		return NULL;

	// This code is ugly as shit, but it'll do for now.
	//
	// It's ugly like this because every time we need to dereference a 
	// block from the free list, we must temporarily map it to a virtual 
	// address first.

	if (allocator.free[order] != NULL) {
		// block's physical address
		phys_addr_t addr = (phys_addr_t)allocator.free[order];

		// map it so we can use the virtual address to dereference it
		temp_map(addr);

		// now TEMP_MAP_ADDR is the virtual address mapped to addr
		struct free_block *blk = (struct free_block*)TEMP_MAP_ADDR;

		// so now we can dereference it
		allocator.free[order] = blk->nxt;
		blk->nxt = NULL;

		// return the PHYSICAL address of the first page
		return (void*)addr;
	}

	uint32_t neworder = order + 1;
	while (neworder <= MAXORDER && allocator.free[neworder] == NULL)
		neworder++;

	if (neworder > MAXORDER)
		return NULL; // out of mem

	uint32_t cur_order = neworder;

	// if there are no blocks of the desired size, we find the next
	// available block size, and split it until we get the block size we
	// want
	while (cur_order > order) {
		// the size of the two halfes we're splitting
		size_t half = ((uint64_t)1 << cur_order) / 2;
		
		// physical address of the first split half
		phys_addr_t baseaddr = (phys_addr_t)allocator.free[cur_order];
		temp_map(baseaddr);
		if (baseaddr == 0)
			return NULL; // defensive - shoudn't happen

		// use the virtual address to actually dereference it
		struct free_block *base = (struct free_block*)TEMP_MAP_ADDR;

		// remove from free list
		allocator.free[cur_order] = base->nxt;
		cur_order--;

		// create new linked list with base of the block as head
		allocator.free[cur_order] = (struct free_block*)baseaddr;

		// physical address of the other half
		phys_addr_t buddyaddr = (phys_addr_t)((uint8_t*)baseaddr + half);
		
		// add it to the linked list as the second element
		base->nxt = (struct free_block*)buddyaddr;

		// map the second half to dereference it
		temp_map(buddyaddr);
		struct free_block *buddy = (struct free_block*)TEMP_MAP_ADDR;

		// remove reference to it's old list
		buddy->nxt = NULL;
	}

	if (allocator.free[cur_order] == NULL)
		return NULL; // defensive check

	// now retaddr is the starting physical address of the block we want to
	// return
	phys_addr_t retaddr = allocator.free[cur_order];
	// temporarily map it
	temp_map(retaddr);

	struct free_block *ret = (struct free_block*)TEMP_MAP_ADDR;
	// remove it from the free list and set it's nxt pointer to be the new
	// head
	allocator.free[cur_order] = ret->nxt;

	// remove old references
	ret->nxt = NULL;

	return (void*)retaddr;
}

void free_pages(void *page, uint32_t order)
{
	phys_addr_t addr = page;

	if (!page)
		return;

	if (order > MAXORDER)
		return;

	while (order < MAXORDER) {
		phys_addr_t buddyaddr = addr ^ (1 << order);
		if (!is_block_free(buddyaddr, order))
			break; // buddy isn't free, can't merge anymore

		remove_from_freelist(buddyaddr, order);

		addr = (addr < buddyaddr) ? addr : buddyaddr;
		order++;
	}

	temp_map(addr);
	struct free_block *f = (struct free_block*)TEMP_MAP_ADDR;
	f->nxt = allocator.free[order];
	allocator.free[order] = addr;        // store physical address
}

