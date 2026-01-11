section .text

extern g_idtr
extern setup_idt_and_idtr
extern remap_pics

global load_idt
load_idt:
	cli ; make sure interrupts are disabled

	call remap_pics         ; initialize and remap the PICs
	call setup_idt_and_idtr ; setup the IDT and IDTR

	lidt [g_idtr] ; load the IDT with the IDTR
	sti           ; enable interrupts
	
	ret

