#include "gdt.h"

static struct segment_desc gdt[3];
struct gdt_desc g_gdtr;

static void create_entry(uint32_t base, uint32_t limit, uint8_t access,
			 uint8_t flags, struct segment_desc *out)
{
	if (!out)
		return;

	out->limit_lo = (uint16_t)limit;
	out->base_lo  = (uint16_t)base;
	out->base_mid = (uint8_t)(base >> 16);
	out->access   = access;
	out->base_hi  = (uint8_t)(base >> 24);
	out->limit_flags_hi = ((limit >> 16) & 0xF) | (flags << 4);
}

void setup_gdt_and_gdtr()
{
	struct segment_desc null, kcode, kdata;

	create_entry(GDT_BASE, NULL_DESC_LIMIT, NULL_DESC_ACCESS, 
		     NULL_DESC_FLAGS, &null);
	create_entry(GDT_BASE, GDT_LIMIT, KCODE_DESC_ACCESS, GDT_FLAGS,
		     &kcode);
	create_entry(GDT_BASE, GDT_LIMIT, KDATA_DESC_ACCESS, GDT_FLAGS, 
		     &kdata);

	gdt[0] = null;
	gdt[1] = kcode;
	gdt[2] = kdata;

	g_gdtr.size   = sizeof(gdt) - 1;
	g_gdtr.offset = (uint32_t)gdt;
}

