#ifndef MMAP_ENTRY_H
#define MMAP_ENTRY_H

#include <stdint.h>

struct __attribute__((packed)) mmap_entry {
	uint32_t size;
	uint64_t addr;
	uint64_t len;
	uint32_t type;
};

#endif

