#ifndef _SPRITE_H_
#define _SPRITE_H_

#include <lcom/lcf.h>
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* A single static sprite loaded from an XPM */
typedef struct {
  uint8_t  *pixmap;
  uint16_t  width;
  uint16_t  height;
} sprite_t;

/* An animated sprite - cycles through an array of frames */
typedef struct {
  sprite_t **frames;
  size_t     num_frames;
  size_t     curr_frame;
  uint16_t   ticks_per_frame;
  uint16_t   ticks_left;
} asprite_t;

/* Create/destroy a static sprite from an XPM */
sprite_t  *sprite_create(xpm_map_t xpm);
void       sprite_destroy(sprite_t *sp);

/* Draw a sprite at (x, y) - transparent pixels are skipped */
int        sprite_draw(sprite_t *sp, int16_t x, int16_t y);

/* Draw a sprite scaled by an integer factor */
int        sprite_draw_scaled(sprite_t *sp, int16_t x, int16_t y, uint8_t scale);

/* Create/destroy an animated sprite from an array of XPMs */
asprite_t *asprite_create(xpm_map_t *xpms, size_t count, uint16_t ticks_per_frame);
void       asprite_destroy(asprite_t *asp);

/* Advance animation by one tick and draw current frame at (x, y) */
int        asprite_tick(asprite_t *asp, int16_t x, int16_t y);
int        asprite_tick_scaled(asprite_t *asp, int16_t x, int16_t y, uint8_t scale);

/* Draw current frame without advancing - useful for paused state */
int        asprite_draw(asprite_t *asp, int16_t x, int16_t y);
int        asprite_draw_scaled(asprite_t *asp, int16_t x, int16_t y, uint8_t scale);

/* Reset animation to first frame */
void       asprite_reset(asprite_t *asp);

#endif
