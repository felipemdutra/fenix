#include <mm/boot_alloc.h>
#include <drivers/vga/vga.h>
#include <boot/multiboot_info.h>
#include <kernel/kpanic.h>

#define MULTIBOOT_MMAP (1 << 6)

void kmain(struct multiboot_info *mbi) {
	tty_init();

	init_bootmemm(mbi->mmap_addr, mbi->mmap_length);

	// TEMPORARY
	int *x = bootmem_alloc(sizeof(int));
	*x = 42;

	if (*x == 42)
		tty_writestr("IT WORKS!\n");

	tty_run();

	while(1)
		;
}

