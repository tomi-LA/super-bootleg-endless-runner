#ifndef _GAME_H_
#define _GAME_H_

#include <lcom/lcf.h>
#include "app_state.h"
#include "i8042.h"

void game_init(void);
void game_on_tick(app_state_t *state);
void game_on_key(uint8_t scancode, app_state_t *state);
void game_on_mouse(struct packet *pkt, app_state_t *state);
void game_destroy(void);
void game_load_assets(void);
void game_unload_assets(void);

#endif
