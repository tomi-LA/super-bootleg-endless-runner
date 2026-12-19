#ifndef _TIMER_H_
#define _TIMER_H_

#include <stdint.h>

extern uint32_t timer_counter;

int  (timer_subscribe_int)(uint8_t *bit_no);
int  (timer_unsubscribe_int)(void);
void (timer_int_handler)(void);

#endif
