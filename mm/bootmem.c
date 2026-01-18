#include <kernel/kpanic.h>
#include <drivers/vga/vga.h>
#include "mmap_entry.h"
#include "bootmem.h"

#define BOOTMEM_MXADDR    0x00800000  // physical 8 MiB
#define BOOTMEM_SIZE      0x00100000  // 1 MiB
#define KVIRTUAL_OFFSET   0xC0000000

#define REGION_USABLE     1

extern char KVIRTUAL_END[];

#define KPHYS_END ((uint32_t)KVIRTUAL_END - KVIRTUAL_OFFSET)

static struct bump_alloc bootmem = {0};

void init_bootmem(uint32_t mmap_addr, uint32_t mmap_len)
{
	// get memory map's virtual addresses
	uint8_t *cur = (uint8_t*)(mmap_addr + KVIRTUAL_OFFSET);
	uint8_t *end = cur + mmap_len;

	while (cur + sizeof(uint32_t) <= end) {
		struct mmap_entry *entry = (struct mmap_entry*)cur;
		size_t entry_len = entry->size + sizeof(uint32_t);

		if (cur + entry_len > end)
			break;
		if (entry->size < sizeof(struct mmap_entry) - sizeof(uint32_t))
			goto skip_entry;
		if (entry->type != REGION_USABLE)
			goto skip_entry;

		uintptr_t rbase = entry->addr;
		uintptr_t rend  = entry->addr + entry->len;

		if (rend < KPHYS_END)
			goto skip_entry;
		if (rbase < KPHYS_END)
			rbase = KPHYS_END;
		if (rbase > BOOTMEM_MXADDR)
			break;
		if (rend > BOOTMEM_MXADDR)
			rend = BOOTMEM_MXADDR;

		size_t region_len = rend - rbase;

		if (region_len >= BOOTMEM_SIZE) {
			bootmem.addr = (void*)(rbase + KVIRTUAL_OFFSET);
			bootmem.base = (uintptr_t)bootmem.addr;
			bootmem.size = BOOTMEM_SIZE;
			return; 			// success
		}

	skip_entry:
		cur += entry_len;
	}

	kpanic("FAILED TO INITIALIZE BOOTMEM ALLOCATOR!\n");
}

void *bootmem_alloc(size_t size, size_t align)
{
	if (size > bootmem.size || size == 0)
		return NULL;

	align = (align == 0) ? 4 : align; // set default alignment

	if (align & (align - 1))
		return NULL;     // provided alignment isn't a power of two

	// align address up
	uintptr_t addr = ((uintptr_t)bootmem.addr + align - 1) & ~(align - 1);

	if (addr + size > bootmem.base + bootmem.size)
		kpanic("THE BOOTMEM ALLOCATOR HAS OVERFLOWN!\n");

	bootmem.addr = (void*)(addr + size);
	return (void*)addr;
}

