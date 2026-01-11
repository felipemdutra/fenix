#include <kernel/cpu/pic.h>
#include <drivers/kbd/atkbd.h>
#include <drivers/vga/vga.h>
#include <io/ports.h>
#include "interrupt_handlers.h"

#define KBD_IRQ         1
#define KBD_CONTROLLER  0x60 // read/write data port

__attribute__((noreturn))
void general_exception_handler()
{
	tty_writestr("EXCEPTION!!!\n");
	__asm__ volatile ("cli; hlt");
	while (1) ;
}

void irq1_isr()
{
	uint8_t sc = inb(KBD_CONTROLLER);
	kbd_handler(sc);	
	pic_send_eoi(KBD_IRQ);
}

