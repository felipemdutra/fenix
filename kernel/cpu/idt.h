#ifndef IDT_H
#define IDT_H

#include <stdint.h>

struct __attribute__((packed)) idt_desc {
	uint16_t size;
	uint32_t offset;
};

struct __attribute__((packed)) idt_gate {
	uint16_t offset_lo;	
	uint16_t seg_selector;
	uint8_t  reserved;
	uint8_t  type;
	uint16_t offset_hi;
};

typedef void (*isr_t)(void); // interrupt service routine type

extern struct idt_desc g_idtr;

void setup_idt_and_idtr();

/**
 * create_idt_gate() - creates a gate with vector number `i` in the IDT
 * @i: the gate's vector number
 * @isr: a pointer to the gate's ISR function 
 * @type: an 8-bit integer that contains the gate's type, DPL and present bit
 *
 * Bits 0-3 of the `type` argument represent the gate's type. Bit 4 is reserved
 * and should be cleared. Bits 5 and 6 represent the DPL (the descriptor's
 * privilege level), and bit 7 is the present bit.
 */
void create_idt_gate(uint8_t i, isr_t isr, uint8_t type);

#endif

