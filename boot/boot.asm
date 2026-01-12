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

align 4
stack_bottom:
	resb 16384
stack_top:

align 4096
page_dir:
	resb 4096
page_table1:
	resb 4096
page_table2:
	resb 4096
page_table3:
	resb 4096
page_table4:
	resb 4096

section .bootstrap_higher_half.text

extern kmain
extern KPHYSICAL_START
extern KVIRTUAL_END

extern load_gdt
extern load_idt

global _start
_start:
	; save the relevant multiboot info structure's variables
	; in our case, just mmap_length and mmap_addr
	mov [multiboot_info_ptr - KVIRTUAL_OFFSET], ebx

	mov ecx, 4 ; we'll map 4 tables
	mov edi, page_table1 - KVIRTUAL_OFFSET ; physical address of the first table
	mov esi, 0 ; first address to map

.setup_tables:
	push ecx      ; save the table's number
	mov ecx, 1024 ; number of entries to map

	.map_entries:
		mov edx, esi
		or  edx, 0x003
		mov [edi], edx ; add entry to table

		add esi, 4096  ; skip to the next page to map
		add edi, 4     ; skip to the next table entry
		loop .map_entries

	pop ecx        ; get next table to index
	loop .setup_tables

.done_mapping:
	; map vga text buffer
	mov esi, 0xB8000
	mov edi, page_table1 - KVIRTUAL_OFFSET + 1023*4

	mov edx, esi
	or  edx, 0x003  ; set writable flag

	mov dword [edi], edx

.setup_pagedir:
	; map the first page table to both virtual addresses 0x00000000 and 0xC0000000
	mov edi, page_table1 - KVIRTUAL_OFFSET + 0x003
	mov dword [page_dir - KVIRTUAL_OFFSET +   0*4], edi
	mov dword [page_dir - KVIRTUAL_OFFSET + 768*4], edi

	mov edi, page_table2 - KVIRTUAL_OFFSET + 0x003
	mov dword [page_dir - KVIRTUAL_OFFSET + 769*4], edi

	mov edi, page_table3 - KVIRTUAL_OFFSET + 0x003
	mov dword [page_dir - KVIRTUAL_OFFSET + 770*4], edi

	mov edi, page_table4 - KVIRTUAL_OFFSET + 0x003
	mov dword [page_dir - KVIRTUAL_OFFSET + 771*4], edi
	
	; set cr3 to point to our page directory
	mov ecx, page_dir - KVIRTUAL_OFFSET	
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
	mov dword [page_dir + 0*4], 0

	; force TLB flush
	mov ecx, cr3
	mov cr3, ecx

	; setup stack
	mov esp, stack_top

	call load_gdt
	call load_idt	

	mov eax, [multiboot_info_ptr]
	add eax, KVIRTUAL_OFFSET
	push eax
	call kmain

	cli	

.idle:	
	hlt
	jmp .idle

