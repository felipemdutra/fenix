#ifndef KMALLOC_H
#define KMALLOC_H

#define HEAP_START	0xC0800000
#define HEAP_SIZE	0x01000000
#define HEAP_END	(HEAP_START + HEAP_SIZE)

#define NUM_HEAP_PGTABLES 4	/* 4 tables cover exactly 16 MiB */

void init_heap();

void *kmalloc(size_t size);

void kfree(void *ptr);

#endif

