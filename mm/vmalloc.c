#include <kernel/kpanic.h>
#include <drivers/vga/vga.h>
#include "page_alloc.h"
#include "kmalloc.h"
#include "paging.h"
#include "vmalloc.h"

#define VM_START	HEAP_END
#define VM_END		0xFFFFFFFF
#define VM_LENGTH	((size_t)(VM_END - VM_START))

#define NUM_KPAGE_TABLES 256

#ifndef KVIRTUAL_OFFSET
#define KVIRTUAL_OFFSET 0xC0000000
#endif

/**
 * struct vm_struct - represents an allocated memory region in the kernel's
 * virtual address space
 * @addr: the region's starting address
 * @size: the region's size in bytes
 * @next: a pointer to the next allocated region
 */
struct vm_struct {
	void *addr;
	size_t size;
	struct vm_struct *next;
};

// linked list of used virtual memory regions
static struct vm_struct *vmlist = NULL;

// kernel's page tables
__attribute__((aligned(4096)))
static struct page_table kpg_tables[NUM_KPAGE_TABLES];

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
			if ((size_t)addr + size > VM_END)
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
	if (node->addr <= vmlist->addr) {
		node->next = vmlist;
		vmlist = node;
		return;
	}

	while (cur->next && node->addr > cur->next->addr)
		cur = cur->next;

	node->next = cur->next;
	cur->next  = node;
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

/**
 * remove_vm() - removes the vm_struct from the vm linked list
 * @vm: the vm_struct to remove
 *
 * Caution: this function DOES NOT free the memory for the vm_struct, only
 * removes it from the list
 */
static void remove_vm(struct vm_struct *vm)
{
	if (!vm || !vmlist)
		return;

	if (vmlist->addr == vm->addr) {
		vmlist = vmlist->next;
		return;
	}

	struct vm_struct *prev = vmlist;
	struct vm_struct *head = vmlist->next;

	while (head) {
		if (head->addr == vm->addr) {
			prev->next = head->next;
			return;
		}

		prev = head;
		head = head->next;
	}

	return;
}

void init_vmm()
{
	vmlist = kmalloc(sizeof(struct vm_struct));
	if (!vmlist)
		kpanic("WHAT?\n");

	// Start the list at the beginning of the VMM's owned virtual memory.
	// With size set to 0, the first allocation will start exactly at
	// VM_START
	vmlist->addr  = (void*)VM_START;
	vmlist->size  = 0;

	vmlist->next  = NULL;

	// skip 2 pages that were already mapped in boot time, plus the heap's
	// page tables
	//
	// also don't map the last page, because that's used by the page
	// allocator
	for (int i = 768+2+NUM_HEAP_PGTABLES; i < 1023; ++i)
		kpgd[i] = ((uint32_t)&kpg_tables[i - 768] - KVIRTUAL_OFFSET) | 0x003;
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

	struct vm_struct *vm = kmalloc(sizeof(struct vm_struct));
	if (!vm)
		return NULL;

	vm->addr  = addr;
	vm->size  = size;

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

		// decrement to get the correct index into kpg_tables
		pdi -= 768;

		// page is present and writable
		kpg_tables[pdi].pages[pti] = phys | 0x003;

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
		phys_addr_t phys = kpg_tables[pdi].pages[pti] & ~0xFFF;
		kpg_tables[pdi].pages[pti] = 0;

		// free page
		free_pages((void*)phys, 0);
		
		addr = (uint8_t*)addr + PAGESIZE;
	}

	__flush_tlb();

	remove_vm(vm);
	kfree(vm);
}

