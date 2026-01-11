#ifndef SEGMENT_H
#define SEGMENT_H

#include <stdint.h>

#define NULL_DESC_ACCESS  0x00
#define KCODE_DESC_ACCESS 0x9A
#define KDATA_DESC_ACCESS 0x92

#define NULL_DESC_LIMIT   0x00000000
#define NULL_DESC_FLAGS   0x0

/* used by every segment */
#define GDT_BASE  0

/* every segment uses these (except for the NULL descriptor) */
#define GDT_FLAGS 0xC
#define GDT_LIMIT 0xFFFFF

/**
 * struct gdt_desc: information about the GDT
 * @size: size of the table in bytes subtracted by 1
 * @offset: linear address of the GDT (not physical, paging applies)
 */
struct __attribute__((packed)) gdt_desc {
	uint16_t size;
	uint32_t offset;
};	

/**
 * struct segment_desc: an entry into the GDT
 * @limit_lo: lower 16 bits of the segment's limit
 * @base_lo: lower 16 bits of the segment's base address
 * @base_mid: middle 8 bits of the segment's base address
 * @access: access byte
 * @limit_flags_hi: lower 4 bits are the high 4 bits of limit, and high 4 bits
 * are the segments's flags
 * @base_hi: upper 8 bits of the segment's base address
 */
struct __attribute__((packed)) segment_desc {
	uint16_t limit_lo;
	uint16_t base_lo;
	uint8_t base_mid;
	uint8_t access;
	uint8_t limit_flags_hi;
	uint8_t base_hi;
};

extern struct gdt_desc g_gdtr;

/**
 * setup_gdt() - initializes the GDT entries and defines the global GDT desc
 */
void setup_gdt_and_gdtr();

#endif

