#ifndef _FONT_H_
#define _FONT_H_

#include <lcom/lcf.h>
#include <stdint.h>

/* Built-in 5x7 font plus one column of spacing. */
#define FONT_CHAR_WIDTH 6
#define FONT_CHAR_HEIGHT 7

int font_init(void);
void font_destroy(void);

/*  Draws a single character at the coordinates
    scale = 1 => 8x13px, scale = 2 => 16x26px and like that */
int font_draw_char(char c, uint16_t x, uint16_t y, uint8_t scale, uint32_t color);

/* Draws a null-terminated string at (x,y) and returns x after the last char */
int font_draw_string(const char *str, uint16_t x, uint16_t y, uint8_t scale, uint32_t color);

/* Returns the pixel width of a string depending on the scale */
uint16_t font_string_width(const char *str, uint8_t scale);

#endif
