#ifndef _KEYBOARD_H_
#define _KEYBOARD_H_

#include <lcom/lcf.h>
#include "../kbc/i8042.h"

extern uint8_t scancode;

int  (keyboard_subscribe_interrupts)(uint8_t *bit_no);
int  (keyboard_unsubscribe_interrupts)(void);
void (kbc_ih)(void);

#endif
