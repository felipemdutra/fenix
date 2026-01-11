#ifndef KPANIC_H
#define KPANIC_H

#include <drivers/vga/vga.h>

__attribute__((noreturn))
static inline void kpanic(const char *msg)
{
	tty_writestr("PANIC!!!\n");
	tty_writestr(msg);
	__asm__ volatile ("cli; hlt;");
	while (1)
		;
}

#endif

