#include <mm/page_alloc.h>
#include <drivers/vga/vga.h>
#include <boot/multiboot_info.h>
#include <kernel/kpanic.h>

#define MULTIBOOT_MMAP (1 << 6)

void kmain(uint32_t mmap_addr, uint32_t mmap_len) {
	// these have no use yet, cast them to stop warnings
	(void)mmap_addr;
	(void)mmap_len;

	tty_init();

	tty_run();

	while(1)
		;
}

