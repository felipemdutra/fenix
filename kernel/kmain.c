#include <drivers/vga/vga.h>
#include <boot/multiboot_info.h>
#include <kernel/kpanic.h>
#include <mm/page_alloc.h>
#include <mm/bootmem.h>
#include <mm/kmalloc.h>

#define MULTIBOOT_MMAP (1 << 6)

void kmain(struct multiboot_info *mbi) {
	tty_init();

	init_bootmem(mbi->mmap_addr, mbi->mmap_length);
	init_pmm(mbi->mmap_addr, mbi->mmap_length);
	init_heap();
	init_vmm();


	tty_run();

	while (1)
		__asm__ volatile ("hlt");
}

