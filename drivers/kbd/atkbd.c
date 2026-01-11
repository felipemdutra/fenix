#include <stddef.h>
#include "atkbd.h"

#define SCANCODE_LCTRL       0x1D
#define SCANCODE_NUMLOCK     0x45
#define SCANCODE_SCROLL_LOCK 0x46
#define SCANCODE_LSHIFT      0x2A
#define SCANCODE_RSHIFT      0x36
#define SCANCODE_LALT        0x38
#define SCANCODE_CAPSLOCK    0x3A

#define KBD_BUF_LEN 256

struct kbd_state {
	char buf[KBD_BUF_LEN];
	size_t wr, rd;
	uint8_t mods;
};

static struct kbd_state kbd_state = {0};

static bool extended = false;

static char scancode_to_char[128] = {
	[0x01] = 0x1B, // escape
	[0x0E] = '\b', // backspace
	[0x0F] = '\t', // tabs
	[0x1C] = '\n', // enter (technically '\r' be we use '\n')
	[0x39] = ' ',

	[0x02] = '1',
	[0x03] = '2',
	[0x04] = '3',
	[0x05] = '4',
	[0x06] = '5',
	[0x07] = '6',
	[0x08] = '7',
	[0x09] = '8',
	[0x0A] = '9',
	[0x0B] = '0',
	[0x0C] = '-',
	[0x0D] = '=',

	[0x10] = 'q',
	[0x11] = 'w',
	[0x12] = 'e',
	[0x13] = 'r',
	[0x14] = 't',
	[0x15] = 'y',
	[0x16] = 'u',
	[0x17] = 'i',
	[0x18] = 'o',
	[0x19] = 'p',
	[0x1A] = '[',
	[0x1B] = ']',

	[0x1E] = 'a',
	[0x1F] = 's',
	[0x20] = 'd',
	[0x21] = 'f',
	[0x22] = 'g',
	[0x23] = 'h',
	[0x24] = 'j',
	[0x25] = 'k',
	[0x26] = 'l',
	[0x27] = ';',
	[0x28] = '\'',
	[0x29] = '`',
	[0x2B] = '\\',

	[0x2C] = 'z',
	[0x2D] = 'x',
	[0x2E] = 'c',
	[0x2F] = 'v',
	[0x30] = 'b',
	[0x31] = 'n',
	[0x32] = 'm',
	[0x33] = ',',
	[0x34] = '.',
	[0x35] = '/',

	// modifiers
	[SCANCODE_LCTRL]    = 0,
	[SCANCODE_LSHIFT]   = 0,
	[SCANCODE_RSHIFT]   = 0,
	[SCANCODE_LALT]     = 0,
	[SCANCODE_CAPSLOCK] = 0,

	// function keys
	[0x3B] = 0,    // F1
	[0x3C] = 0,    // F2
	[0x3D] = 0,    // F3
	[0x3E] = 0,    // F4
	[0x3F] = 0,    // F5
	[0x40] = 0,    // F6
	[0x41] = 0,    // F7
	[0x42] = 0,    // F8
	[0x43] = 0,    // F9
	[0x44] = 0,    // F10
	[0x57] = 0,    // F11
	[0x58] = 0,    // F12

	// lock keys
	[SCANCODE_NUMLOCK]     = 0,
	[SCANCODE_SCROLL_LOCK] = 0,

	[0x37] = '*',
	[0x47] = '7',
	[0x48] = '8',
	[0x49] = '9',
	[0x4A] = '-',
	[0x4B] = '4',
	[0x4C] = '5',
	[0x4D] = '6',
	[0x4E] = '+',
	[0x4F] = '1',
	[0x50] = '2',
	[0x51] = '3',
	[0x52] = '0',
	[0x53] = '.',
};

static enum kbd_modifier get_mod_type(uint8_t sc)
{
	switch (sc) {
	case SCANCODE_LCTRL:
		return MOD_LCTRL;
	case SCANCODE_NUMLOCK:
		return MOD_NUMLOCK;
	case SCANCODE_SCROLL_LOCK:
		return MOD_SCROLL_LOCK;
	case SCANCODE_LSHIFT:
		return MOD_LSHIFT;
	case SCANCODE_RSHIFT:
		return MOD_RSHIFT;
	case SCANCODE_LALT:
		return MOD_LALT;
	case SCANCODE_CAPSLOCK:
		return MOD_CAPSLOCK;
	default:
		return MOD_NONE;
	}	
}

void kbd_handler(uint8_t scancode)
{
	enum kbd_modifier mod = get_mod_type(scancode);
	bool is_make = (scancode & 0x80) == 0 ? true : false;

	// handle the previous key, which was an extended key
	if (extended) {
		// no extended key handling yet
			
		extended = false;
		return;
	}

	extended = scancode == 0xE0 ? true : false;

	if (extended)
		return;
	
	if (mod != MOD_NONE) {
		if (is_make)
			kbd_state.mods |= mod;
		else
			kbd_state.mods &= ~mod;
		return;
	}

	// handle the key normally
	if (is_make) {
		char c = scancode_to_char[scancode];
		kbd_state.buf[kbd_state.wr] = c;
		kbd_state.wr = (kbd_state.wr + 1) % KBD_BUF_LEN;
	}
}

char kbd_getc()
{
	while (kbd_state.rd == kbd_state.wr)
		__asm__ volatile ("hlt");

	char c = kbd_state.buf[kbd_state.rd];
	kbd_state.rd = (kbd_state.rd + 1) % KBD_BUF_LEN;
	return c;
}

