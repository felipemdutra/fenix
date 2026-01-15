#include <libc/string.h>
#include <drivers/kbd/atkbd.h>
#include "vga.h"

size_t  tty_row;
size_t  tty_col;
uint8_t tty_color;

uint16_t *tty_buf = (uint16_t*)VGA;

static inline uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg)
{
       	return fg | bg << 4;
}

static inline uint16_t vga_entry(unsigned char uc, uint8_t color)
{
	return (uint16_t) uc | (uint16_t) color << 8;
}

void tty_init()
{
	tty_row   = 0;
	tty_col   = 0;
	tty_color = vga_entry_color(VGA_COLOR_WHITE, VGA_COLOR_BLUE);

	for (size_t y = 0; y < VGA_HEIGHT; ++y) {
		for (size_t x = 0; x < VGA_WIDTH; ++x) {
			tty_buf[y * VGA_WIDTH + x] = vga_entry(' ', tty_color);
		}
	}
}

void tty_setcolor(uint8_t clr)
{
	tty_color = clr;
}

void tty_putentry(char c, uint8_t clr, size_t x, size_t y)
{
	tty_buf[y * VGA_WIDTH + x] = vga_entry(c, clr);
}

void tty_putc(char c)
{
	switch (c) {
	case '\n':
		tty_col = 0;
		tty_row++;
		break;
	case '\b':
		if (tty_row == 0 && tty_col == 0)
			break;

		if (tty_col == 0) {
			tty_row--;
			tty_col = VGA_WIDTH;
		} else
			tty_col--;

		tty_putc(' ');

		if (tty_col == 0) {
			if (tty_row > 0) {
				tty_row--;
				tty_col = VGA_WIDTH -1;
			}
		} else
			tty_col--;

		break;
	case '\t':
		if ((tty_col += 8) >= VGA_WIDTH)
			tty_col = VGA_WIDTH;
		else
			tty_col += 8;
		break;
	default:
		tty_putentry(c, tty_color, tty_col, tty_row);
		if (++tty_col == VGA_WIDTH) {
			tty_col = 0;
			if (++tty_row == VGA_HEIGHT)
				tty_row = 0;
		}

		break;
	}
}

void tty_write(const char *data, size_t size)
{
	for (size_t i = 0; i < size; ++i)
		tty_putc(data[i]);
}

void tty_writestr(const char *str)
{
	tty_write(str, strlen(str));
}

void tty_writehex(uint32_t hex)
{
	const char hex_digits[] = "0123456789ABCDEF";
	char buf[12];
	buf[0] = '0';
	buf[1] = 'x';

	for (int i = 7; i >= 0; --i)
		buf[2 + (7 - i)] = hex_digits[(hex >> (i * 4)) & 0xF];
	buf[10] = '\n';
	buf[10] = '\0';
	tty_writestr(buf);
}

void tty_run()
{
	while (1) {
		char c = kbd_getc();
		tty_putc(c);
	}
}
