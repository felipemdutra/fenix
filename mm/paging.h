#ifndef PAGING_H
#define PAGING_H

#define PAGESIZE 4096

struct page_table {
	uintptr_t pages[1024];
};

#endif

