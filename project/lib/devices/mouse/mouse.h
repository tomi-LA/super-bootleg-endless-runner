#ifndef _MOUSE_H_
#define _MOUSE_H_

#include <lcom/lcf.h>
#include <stdbool.h>
#include <stdint.h>

extern struct packet mouse_pkt;

int     (mouse_subscribe_int)(uint8_t *bit_no);
int     (mouse_unsubscribe_int)(void);
int     (mouse_enable_stream_data_reporting)(void);
int     (mouse_disable_stream_data_reporting)(void);
void    (mouse_ih)(void);
bool    (mouse_byte_ready)(void);
uint8_t (mouse_get_byte)(void);
bool    (mouse_build_packet)(struct packet *pp, uint8_t byte);

#endif
