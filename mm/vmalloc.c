#include <stdbool.h>
#include <kernel/kpanic.h>
#include <drivers/vga/vga.h>
#include "vmalloc.h"
#include "page_alloc.h"
#include "bootmem.h"

// The 8 initial MiB of virtual memory is already mapped and reserved by the
// kernel.
#define KLENGTH		 0x00800000
#define KVIRTUAL_START 	 0xC0000000
#define VIRTUALMEM_MAX   0xFFFFFFFF

#define NUM_KPAGE_TABLES 256
#define ALIGN4BYTES      4

#ifndef KVIRTUAL_OFFSET
# define KVIRTUAL_OFFSET 0xC0000000
#endif

/**
 * struct vm_struct - represents an allocated memory region in the kernel's
 * address space
 * @addr: the region's starting address
 * @size: the region's size in bytes
 * @next: a pointer to the next allocated region
 */
struct vm_struct {
	void *addr;
	size_t size;
	bool inuse;
	struct vm_struct *next;
};

/**
 * struct pt_struct - represents a page table
 */
struct pt_struct {
	uintptr_t table[1024];
};

// linked list of used virtual memory regions
static struct vm_struct *vmlist = NULL;

__attribute__((aligned(4096)))
static struct pt_struct kpage_tables[NUM_KPAGE_TABLES]; // kernel's page tables

// kpage_tables[i] = kpgd[i + 768]
extern uintptr_t kpgd[1024];

/**
 * find_free_vm() - find free virtual memory region
 * @size: size in bytes of the region needed
 *
 * Searches for a contiguous virtual address range of at least @size bytes that
 * is not currently allocated.
 *
 * Return: unmapped virtual address of the free region, or NULL if none found
 */
static void *find_free_vm(size_t size)
{
	struct vm_struct *cur = vmlist;

	while (cur) {
		void *addr = ALIGN((uint8_t*)cur->addr + cur->size, PAGESIZE);

		if (!cur->next) {
			if ((size_t)addr + size > VIRTUALMEM_MAX)
				return NULL; 	// not enough contiguous memory

			return addr;
		}

		if (cur->next->addr <= addr) 	// defensive check
			goto next;

		// check if space between two allocated regions is big enough
		size_t freelen = (uint8_t*)cur->next->addr - (uint8_t*)addr;
		if (size > freelen)
			goto next;

		// is big enough, we found our address
		return addr;

	next:	
		cur = cur->next;
	}

	return NULL;
}

static void insert_sorted(struct vm_struct *node)
{
	struct vm_struct *cur  = vmlist;
	node->next = NULL;

	// empty list, node is the new head
	if (!cur) {
		vmlist = node;
		return;
	}

	// insert at head
	if (node->addr < vmlist->addr) {
		node->next = vmlist;
		vmlist = node;
		return;
	}

	while (cur->next && node->addr > cur->next->addr)
		cur = cur->next;

	node->next = cur->next;
	cur->next  = node;
}

static struct vm_struct *find_and_remove_unused_vm_struct()
{
	struct vm_struct *cur  = vmlist;
	struct vm_struct *prev = NULL;

	if (!cur)
		return NULL;

	// handle head case
	if (!cur->inuse) {
		vmlist = vmlist->next;
		return cur;
	}

	prev = cur;
	cur = cur->next;

	while (cur) {
		if (!cur->inuse) {
			prev->next = cur->next;

			break;
		}

		prev = cur;
		cur  = cur->next;
	}

	return cur;
}

/**
 * find_vm() - searches for a vm_struct in vmlist that has the base addr
 */
static struct vm_struct *find_vm(void *addr)
{
	struct vm_struct *cur = vmlist;

	while (cur) {
		if (cur->addr == addr)
			return cur;	

		cur = cur->next;
	}

	return NULL;
}

void init_vmm()
{
	static bool init;

	if (init)
		return;

	init = true;

	vmlist = bootmem_alloc(sizeof(struct vm_struct), ALIGN4BYTES);
	if (!vmlist)
		kpanic("WHAT?\n");

	vmlist->addr  = (void*)KVIRTUAL_START;
	vmlist->size  = KLENGTH;
	vmlist->inuse = true;
	vmlist->next  = NULL;

	// start at 770, because 768 and 769 are already mapped
	for (int i = 770; i < 1023; ++i)
		kpgd[i] = ((uint32_t)&kpage_tables[i - 768] - KVIRTUAL_OFFSET) | 0x003;
}

void *vmalloc(size_t size)
{
	if (size == 0)
		return NULL;

	// vmalloc works at page granularity
	size = ALIGN(size, PAGESIZE);

	void *addr = find_free_vm(size);
	if (!addr) {
		return addr;
	}

	// see if there's an unused vm_struct in the linked list
	struct vm_struct *vm = find_and_remove_unused_vm_struct();
	if (!vm) {
		// allocate a new vm_struct
		vm = bootmem_alloc(sizeof(struct vm_struct), ALIGN4BYTES);
		if (!vm)
			return NULL;
	}

	vm->addr  = addr;
	vm->size  = size;
	vm->inuse = true;
	insert_sorted(vm);

	// allocate physical pages and map them to the virtual addresses
	size_t nrpages = size / PAGESIZE;
	void *curvirt  = addr;

	while (nrpages--) {
		phys_addr_t phys = (phys_addr_t)alloc_pages(0);

		uint32_t pti = (((uint32_t)curvirt >> 12) & 0x3FF);
		uint32_t pdi = (((uint32_t)curvirt >> 22) & 0x3FF);
		if (pdi < 768)
			kpanic("THIS WASN'T SUPPOSED TO HAPPEN\n");

		// decrement to get the correct index into kpage_tables
		pdi -= 768;

		// page is present and writable
		kpage_tables[pdi].table[pti] = phys | 0x003;

		curvirt = (uint8_t*)curvirt + PAGESIZE;	
	}

	__flush_tlb();

	return addr;
}

void vfree(void *addr)
{
	if (!addr)
		return;

	struct vm_struct *vm = find_vm(addr);
	if (!vm)
		return;

	size_t nrpages = vm->size / PAGESIZE;

	while (nrpages--) {
		uint32_t pti = ((uint32_t)addr  >> 12) & 0x3FF;
		uint32_t pdi = (((uint32_t)addr >> 22) & 0x3FF) - 768;

		// get physical address from table
		phys_addr_t phys = kpage_tables[pdi].table[pti] & ~0xFFF;
		kpage_tables[pdi].table[pti] = 0;

		// free page
		free_pages((void*)phys, 0);
		
		addr = (uint8_t*)addr + PAGESIZE;
	}

	__flush_tlb();

	vm->inuse = false;
}

