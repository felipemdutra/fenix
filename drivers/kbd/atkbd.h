#ifndef ATKBD_H
#define ATKBD_H

#include <stdbool.h>
#include <stdint.h>

enum kbd_modifier {
	MOD_CAPSLOCK     = 1 << 0,
	MOD_NUMLOCK      = 1 << 1,
	MOD_SCROLL_LOCK  = 1 << 2,
	MOD_LSHIFT       = 1 << 3,
	MOD_RSHIFT       = 1 << 4,
	MOD_LCTRL        = 1 << 5,
	MOD_LALT         = 1 << 6,
	MOD_NONE         = 0
};

void kbd_handler(uint8_t scancode);

char kbd_getc();

#endif

