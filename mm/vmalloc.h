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
 * Allocates a virtually contiguous region of memory of at least @size bytes.
 * The size is rounded up to the nearest page boundary. Physical pages backing
 * this allocation can be non-contiguous.
 *
 * The allocated memory is mapped with read/write permissions in kernel space
 * and is immediately usable upon return.
 *
 * Return: Virtual address of the allocated region on success, NULL on failure
 * (no virtual address space available or insufficient physical memory).
 */
void *vmalloc(size_t size);

/**
 * vfree() - frees memory allocated by vmalloc()
 * @ptr: pointer to the memory region to free, returned by vmalloc()
 *
 * Frees the virtual memory region previously allocated by vmalloc(). This
 * function unmaps all pages in the region, returns the physical pages to the
 * page allocator and marks the virtual address space as available for reuse.
 *
 * Passing NULL is safe, and does nothing.
 *
 * The pointer must be the exact address returned by vmalloc().
 */
void vfree(void *ptr);

#endif

