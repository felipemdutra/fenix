#include <stddef.h>
#include <kernel/kpanic.h>
#include <drivers/vga/vga.h>
#include "boot_alloc.h"
#include "mmap_entry.h"

#define REGION_USABLE   1
#define PAGESIZE        4096           // page size in bytes
#define MXADDR          0x01000000     // 16 MiB
#define ALIGNTOPAGE     0xFFFFF000
#define ALIGNTOINT      0x00000003
#define KVIRTUAL_OFFSET 0xC0000000

extern char KVIRTUAL_END[];

struct boot_alloc {
	uint32_t base_addr;
	uint8_t *ptr;
};

static struct boot_alloc allocator = {0};

void init_bootmemm(uint32_t mmap_addr, uint32_t mmap_len)
{
	// Here's what we're doing in this function:
	//
	// During boot time, we direct mapped 8 MiB physical memory
	// (starting from 0x00000000) to virtual.
	//
	// Assuming there is at least one usable memory region at least 1 MiB
	// long after the kernel's address space and before we hit the 8 MiB
	// limit, we use that region for this bump allocator.
	//
	// This bump allocator serves for things such as PMM initialization,
	// and that's basically it. After PMM is initialized, this has no use
	// (except for storing whatever the PMM had allocated, which might
	// still be in use).
	uint8_t *cur = (uint8_t*)(mmap_addr + KVIRTUAL_OFFSET);
	uint8_t *end = cur + mmap_len;

	while (cur + sizeof(uint32_t) <= end) {
		struct mmap_entry *entry = (struct mmap_entry*)cur;
		size_t bytestotal = entry->size + sizeof(uint32_t);

		if (cur + entry->size + sizeof(uint32_t) > end)
			goto skip_entry;
		if (entry->size < sizeof(struct mmap_entry) - sizeof(uint32_t))
			goto skip_entry;
		if (entry->type != REGION_USABLE)
		 	goto skip_entry;

		uint64_t rbase = entry->addr;
		uint64_t rend  = entry->addr + entry->len;

		if (rend < (uint32_t)KVIRTUAL_END - KVIRTUAL_OFFSET)
			goto skip_entry;
		if (rbase < (uint32_t)KVIRTUAL_END - KVIRTUAL_OFFSET)
			rbase = (uint32_t)KVIRTUAL_END - KVIRTUAL_OFFSET;

		if (rbase > MXADDR)
			break;
		if (rend > MXADDR)
			rend = MXADDR;

		uint32_t len = rend - rbase;

		if (len >= BOOTALLOC_LIMIT) {
			allocator.base_addr = (uint32_t)rbase + KVIRTUAL_OFFSET;
			allocator.ptr       = (uint8_t*)allocator.base_addr;
			return;
		}

		skip_entry:
			cur += bytestotal;
	}

	kpanic("Failed to initialize the boot allocator");
}

void *bootmem_alloc(size_t n)
{
	if (n == 0)
		return NULL;

	// align address to 4 bytes
	uintptr_t addr = ((uintptr_t)allocator.ptr + 3) & ~3;

	// check if requested size can't be provided
	if (addr + n > allocator.base_addr + BOOTALLOC_LIMIT)
		kpanic("The boot allocator has overflown!");

	allocator.ptr = (uint8_t*)(addr + n);
	return (void*)addr;
}

