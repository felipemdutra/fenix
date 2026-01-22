#ifndef KMALLOC_H
#define KMALLOC_H

void init_heap();

void *kmalloc(size_t size);

void kfree(void *ptr);

#endif

