#include <io/ports.h>
#include "pic.h"

void pic_send_eoi(uint8_t irq)
{
	if (irq > 7)
		outb(PIC2_CMD, PIC_EOI);
	outb(PIC1_CMD, PIC_EOI);
}

void remap_pics()
{
	outb(PIC1_CMD, ICW1_INIT | ICW1_ICW4);
	io_wait();
	outb(PIC2_CMD, ICW1_INIT | ICW1_ICW4);
	io_wait();

	outb(PIC1_DATA, PIC1_OFFSET);
	io_wait();
	outb(PIC2_DATA, PIC2_OFFSET);
	io_wait();

	// tell PIC1 that there is a worker PIC (PIC2)
	outb(PIC1_DATA, 1 << CASCADE_IRQ);
	io_wait();
	// tell PIC2 it's cascade number
	outb(PIC2_DATA, CASCADE_IRQ);
	io_wait();

	// have the PICs use 8086 mode
	outb(PIC1_DATA, ICW4_8086);
	io_wait();
	outb(PIC2_DATA, ICW4_8086);
	io_wait();

	// mask all IRQs because we don't have any ISRs setup yet
	outb(PIC1_DATA, 0xFD);
	outb(PIC2_DATA, 0xFF);
}

