#include "idt.h"

static struct idt_gate idt[256];
struct idt_desc g_idtr;

extern void *isr_stub_table[];
extern void irq1_isr_stub(void);

#define KCODE_SS 0x08 // kernel mode code segment selector

void create_idt_gate(uint8_t i, isr_t isr, uint8_t type)
{
	uint32_t offset = (uint32_t)isr;

	idt[i].offset_lo    = (uint16_t)offset;
	idt[i].seg_selector = KCODE_SS;
	idt[i].reserved     = 0;
	idt[i].type         = type;
	idt[i].offset_hi    = (uint16_t)(offset >> 16);
}

void setup_idt_and_idtr()
{
	// set exception interrupts 
	for (int i = 0; i < 32; ++i)
		create_idt_gate(i, isr_stub_table[i], 0x8E);

	// keyboard gate
	create_idt_gate(33, irq1_isr_stub, 0x8E);

	g_idtr.offset = (uint32_t)idt;
	g_idtr.size   = sizeof(idt) - 1;
}

