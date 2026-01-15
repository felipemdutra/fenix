; define multiboot1 constants
ALIGNKMODULES  equ 1 << 0
PROVIDEMEMINFO equ 1 << 1

MAGIC    equ 0x1BADB002
FLAGS    equ ALIGNKMODULES | PROVIDEMEMINFO
CHECKSUM equ -(MAGIC + FLAGS)

; use this to subtract virtual addresses to get physical addresses
KVIRTUAL_OFFSET equ 0xC0000000

section .multiboot

dd MAGIC
dd FLAGS
dd CHECKSUM

section .data

multiboot_info_ptr: dd 0

section .bss

align 16
stack_bottom:
	resb 16384
stack_top:

align 4096
global boot_page_dir
boot_page_dir:
	resb 4096
boot_page_table:
	resb 4096

section .bootstrap_higher_half.text

extern kmain
extern KPHYSICAL_START
extern KVIRTUAL_END

extern load_gdt
extern load_idt

global _start
_start:
	; save the multiboot info pointer
	mov [multiboot_info_ptr - KVIRTUAL_OFFSET], ebx

	mov edi, boot_page_table - KVIRTUAL_OFFSET ; physical address of the first entry
	mov ecx, 1023 ; number of addresses to map
	mov esi, 0 ; first address to map

.maptable:
	cmp esi, KVIRTUAL_END - KVIRTUAL_OFFSET
	jge .done_mapping

	mov edx, esi
	or  edx, 0x003
	mov [edi], edx ; add entry to table

	add esi, 4096  ; skip to the next page to map
	add edi, 4     ; skip to the next table entry
	loop .maptable

.done_mapping:
	; map vga text buffer
	mov esi, 0xB8000
	mov edi, boot_page_table - KVIRTUAL_OFFSET + 1023*4

	mov edx, esi
	or  edx, 0x003  ; set writable flag

	mov dword [edi], edx

.setup_pagedir:
	; map the first page table to both virtual addresses 0x00000000 and 0xC0000000
	mov edi, boot_page_table - KVIRTUAL_OFFSET
	or  edi, 0x003
	mov dword [boot_page_dir - KVIRTUAL_OFFSET +   0*4], edi
	mov dword [boot_page_dir - KVIRTUAL_OFFSET + 768*4], edi

	; set cr3 to point to our page directory
	mov ecx, boot_page_dir - KVIRTUAL_OFFSET
	mov cr3, ecx

	; enable paging and the write-protect bit
	mov ecx, cr0
	or  ecx, 0x80010000
	mov cr0, ecx

	lea ecx, [.higher_half]
	jmp ecx

section .text
.higher_half:
	; unmap identity
	mov dword [boot_page_dir + 0*4], 0

	; force TLB flush
	mov ecx, cr3
	mov cr3, ecx

	; setup stack
	mov esp, stack_top

	call load_gdt
	call load_idt	

	mov eax, [multiboot_info_ptr]

	; the region where the info ptr lives is now mapped to higher half, so
	; add the virtual offset to the ptr
	add eax, KVIRTUAL_OFFSET
	push eax
	call kmain

	cli	

.idle:	
	hlt
	jmp .idle

