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
	//init_vmm();

	int *x = kmalloc(24 * sizeof(int));
	if (!x)
		tty_writestr("wtf\n");

	for (size_t i = 0; i < 24; ++i)
		x[i] = 0xDEADBEEF;

	for (size_t i = 0; i < 24; ++i) {
		tty_writestr("x[");
		tty_writehex(i);
		tty_writestr("]: ");
		tty_writehex(x[i]);
		tty_writestr("\n");
	}

	kfree(x);
	tty_writestr("let's fucking go\n");

	tty_run();

	while (1)
		__asm__ volatile ("hlt");
}

