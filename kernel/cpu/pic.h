#ifndef PIC_H
#define PIC_H

#include <stdint.h>

#define PIC1      0x0020
#define PIC2      0x00A0

#define PIC1_CMD  PIC1 
#define PIC1_DATA 0x0021 

#define PIC2_CMD  PIC2 
#define PIC2_DATA 0x00A1

#define PIC_EOI   0x0020

#define ICW1_INIT 0x10
#define ICW1_ICW4 0x01
#define ICW4_8086 0x01

#define CASCADE_IRQ 2

/*
 * The PICs use vector numbers 0-7 (PIC1) and 8 - 15 (PIC2) by default. But
 * those numbers are already used by the CPU exceptions (0-31), so we need to
 * remap them to unused vector numbers. In this case, we set PIC1's new vector
 * number as 32 (so now IRQ1 = 32 + 1, etc.) and PIC2 as 40 (not 33, because
 * that's in use by the PIC1.
 */
#define PIC1_OFFSET 32
#define PIC2_OFFSET 40

/**
 * pic_send_eoi - sends an End Of Interrupt signal to the PICs
 * @irq: vector number of the IRQ that was just finalized
 */
void pic_send_eoi(uint8_t irq);

/**
 * remap_pics() - remaps the PICs vector numbers to not overlap with CPU 
 * exceptions
 */
void remap_pics();

#endif

