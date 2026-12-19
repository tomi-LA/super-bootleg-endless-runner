#ifndef _MENU_H_
#define _MENU_H_

#include <lcom/lcf.h>
#include "app_state.h"
#include "../lib/devices/kbc/i8042.h"

/* Number of buttons */
#define MENU_BTN_COUNT 3

/* Button indice */
#define MENU_BTN_START 0
#define MENU_BTN_SETTINGS 1
#define MENU_BTN_EXIT 2

/* Colors */
#define MENU_COLOR_OVERLAY 0x55000000
#define MENU_COLOR_PANEL 0x1A230A
#define MENU_COLOR_PANEL_BORDER 0x7AB648
#define MENU_COLOR_BTN_NORMAL 0x325A14
#define MENU_COLOR_BTN_SELECTED 0x5AA01E
#define MENU_COLOR_BTN_BORDER 0xF5D020
#define MENU_COLOR_TEXT 0xD0F0A0
#define MENU_COLOR_TEXT_ACTIVE 0xFFFFFF
#define MENU_COLOR_CURSOR 0xF5D020
#define MENU_COLOR_TITLE 0xF5D020

/* Layout ratio */
#define MENU_BTN_WIDTH_RATIO 3
#define MENU_BTN_HEIGHT_RATIO 12
#define MENU_BTN_SPACING_RATIO 30
#define MENU_FONT_SCALE_RATIO 80
#define MENU_OVERLAY_ALPHA 0x88

void menu_init(void);
void menu_on_tick(app_state_t *state);
void menu_on_key(uint8_t scancode, app_state_t *state);
void menu_on_mouse(struct packet *pkt, app_state_t *state);
void menu_destroy(void);

#endif
