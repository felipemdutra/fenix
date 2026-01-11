#ifndef INTERRUPT_HANDLERS_H
#define INTERRUPT_HANDLERS_H

__attribute__((noreturn))
void general_exception_handler(); // just hangs forever

/**
 * irq1_isr() - Interrupt Service Routine for IRQ 1 (keyboard's IRQ line)
 */
void irq1_isr();

#endif

