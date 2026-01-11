
ENTRY(_start)

OFFSET = 0xC0000000;

SECTIONS
{
	. = 1M;
	KPHYSICAL_START = .;

	.multiboot : {
		*(.multiboot)	
	}

	.bootstrap_higher_half.text : {
		*(.bootstrap_higher_half.text)
	}

	. += OFFSET;
	.text ALIGN(4K) : AT(ADDR(.text) - OFFSET)
	{
		*(.text)
	}

	.rodata ALIGN(4K) : AT(ADDR(.rodata) - OFFSET)
	{
		*(.rodata)
	}

	.data ALIGN(4K) : AT(ADDR(.data) - OFFSET)
	{
		*(.data)
	}

	.bss ALIGN(4K) : AT(ADDR(.bss) - OFFSET)
	{
		*(COMMON)
		*(.bss)
	}

	KVIRTUAL_END = .;
}

