; define multiboot1 constants
ALIGNKMODULES  equ 1 << 0
PROVIDEMEMINFO equ 1 << 1

MAGIC    equ 0x1BADB002
FLAGS    equ ALIGNKMODULES | PROVIDEMEMINFO
CHECKSUM equ -(MAGIC + FLAGS)

; use this to subtract virtual addresses to get physical addresses
KVIRTUAL_OFFSET equ 0xC0000000

MMAP_LENGTH_OFFSET equ 0x2C ; offset into the multiboot info structure for mmap_length
MMAP_ADDR_OFFSET   equ 0x30 ; offset into the multiboot info structure for mmap_addr

section .multiboot

dd MAGIC
dd FLAGS
dd CHECKSUM

section .data

mmap_len:  dd 0
mmap_addr: dd 0

section .bss

align 4
stack_bottom:
	resb 16384
stack_top:

align 4096
page_dir:
	resb 4096
page_table:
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
	mov eax, [ebx + MMAP_LENGTH_OFFSET]
	mov [mmap_len  - KVIRTUAL_OFFSET], eax

	mov eax, [ebx + MMAP_ADDR_OFFSET]
	mov [mmap_addr - KVIRTUAL_OFFSET], eax

	mov edi, page_table - KVIRTUAL_OFFSET ; page table's physical address
	mov esi, 0                            ; first address to map
	mov ecx, 1023

.maploop:
	cmp esi, KVIRTUAL_END - KVIRTUAL_OFFSET 
	jge .done_mapping
	
	mov edx, esi

	; TODO: mark .text and .rodata as non-writable
	or  edx, 0x003
	mov dword [edi], edx

.skip_entry:
	add esi, 4096
	add edi, 4
	loop .maploop

.done_mapping:
	; map vga text buffer
	mov esi, 0xB8000
	mov edi, page_table - KVIRTUAL_OFFSET + 1023*4

	mov edx, esi
	or  edx, 0x003  ; set writable flag

	mov dword [edi], edx

	; map the page table to both virtual addresses 0x00000000 and 0xC0000000
	mov edi, page_table - KVIRTUAL_OFFSET + 0x003
	mov dword [page_dir - KVIRTUAL_OFFSET +   0*4], edi
	mov dword [page_dir - KVIRTUAL_OFFSET + 768*4], edi
	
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

	push dword [mmap_len]
	push dword [mmap_addr]
	call kmain

	cli	

.idle:	
	hlt
	jmp .idle

