KCODE_OFFSET equ 0x0008
KDATA_OFFSET equ 0x0010

section .text

extern g_gdtr
extern setup_gdt_and_gdtr

global load_gdt 
load_gdt:
	cli ; make sure interrupts are disabled

	call setup_gdt_and_gdtr ; fills the GDT and loads g_gdtr
	lgdt [g_gdtr]

	jmp KCODE_OFFSET:.reload_cs ; far jmp to reload Code Segment register
				    ; and other segment registers.
.reload_cs:
	mov ax, KDATA_OFFSET	

	mov ds, ax
	mov ss, ax
	mov es, ax
	mov fs, ax
	mov gs, ax

	ret

