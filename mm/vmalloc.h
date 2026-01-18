#ifndef VMALLOC_H
#define VMALLOC_H

#include <stddef.h>

/**
 * init_vmm() - initializes the Virtual Memory Manager subsystem
 */
void init_vmm();

/**
 * vmalloc() - allocates a contiguous memory region in the virtual address
 * space
 * @size: the requested size of the memory region in bytes
 *
 * TODO: doc ts
 */
void *vmalloc(size_t size);

void vfree(void *ptr);

#endif

