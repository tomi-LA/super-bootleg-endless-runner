#include "sprite.h"
#include "graphics.h"
#include <stdlib.h>
#include <string.h>

static bool is_transparent(uint32_t pixel) {
  uint32_t rgb  = pixel & 0x00FFFFFF;
  uint8_t r = rgb & 0xFF;
  uint8_t g = (rgb >> 8) & 0xFF;
  uint8_t b = (rgb >> 16) & 0xFF;

  return r <= 2 && g <= 2 && b <= 2;
}

sprite_t *sprite_create(xpm_map_t xpm) {
  sprite_t *sp = malloc(sizeof(sprite_t));
  if (sp == NULL) {
    return NULL;
  }

  xpm_image_t img;
  uint8_t *data = xpm_load(xpm, XPM_8_8_8_8, &img);
  if (data == NULL) {
    free(sp);
    return NULL;
  }

  size_t size   = (size_t) img.width * img.height * 4;
  sp->pixmap    = malloc(size);
  if (sp->pixmap == NULL) {
    free(data);
    free(sp);
    return NULL;
  }

  memcpy(sp->pixmap, data, size);
  free(data);
  sp->width  = img.width;
  sp->height = img.height;
  return sp;
}

void sprite_destroy(sprite_t *sp) {
  if (sp == NULL) {
    return;
  }
  free(sp->pixmap);
  free(sp);
}

static uint32_t sprite_pixel_at(sprite_t *sp, uint16_t row, uint16_t col) {
  size_t idx = ((size_t) row * sp->width + col) * 4;
  uint32_t pixel = 0;
  pixel |= (uint32_t) sp->pixmap[idx + 0];
  pixel |= (uint32_t) sp->pixmap[idx + 1] << 8;
  pixel |= (uint32_t) sp->pixmap[idx + 2] << 16;
  pixel |= (uint32_t) sp->pixmap[idx + 3] << 24;
  return pixel;
}

int sprite_draw(sprite_t *sp, int16_t x, int16_t y) {
  return sprite_draw_scaled(sp, x, y, 1);
}

int sprite_draw_scaled(sprite_t *sp, int16_t x, int16_t y, uint8_t scale) {
  if (sp == NULL || scale == 0) {
    return 1;
  }

  for (uint16_t row = 0; row < sp->height; row++) {
    for (uint16_t col = 0; col < sp->width; col++) {
      uint32_t pixel = sprite_pixel_at(sp, row, col);
      if (is_transparent(pixel)) {
        continue;
      }

      uint32_t color = pixel & 0x00FFFFFF;

      /* A source pixel maps to a scale×scale block. Fill it with one
         clamped rectangle write instead of scale² bounds-checked pixel
         calls — same pixels, far less overhead. */
      int32_t bx = x + (int32_t) col * scale;
      int32_t by = y + (int32_t) row * scale;
      int32_t bw = scale;
      int32_t bh = scale;

      if (bx < 0) { bw += bx; bx = 0; }
      if (by < 0) { bh += by; by = 0; }
      if (bw <= 0 || bh <= 0) {
        continue;
      }
      if (bx >= (int32_t) mode_info.XResolution ||
          by >= (int32_t) mode_info.YResolution) {
        continue;
      }

      vg_draw_rectangle((uint16_t) bx, (uint16_t) by,
                        (uint16_t) bw, (uint16_t) bh, color);
    }
  }
  return 0;
}

asprite_t *asprite_create(xpm_map_t *xpms, size_t count, uint16_t ticks_per_frame) {
  if (xpms == NULL || count == 0) {
    return NULL;
  }

  asprite_t *asp = malloc(sizeof(asprite_t));
  if (asp == NULL) {
    return NULL;
  }

  asp->frames = malloc(sizeof(sprite_t *) * count);
  if (asp->frames == NULL) {
    free(asp);
    return NULL;
  }

  for (size_t i = 0; i < count; i++) {
    asp->frames[i] = sprite_create(xpms[i]);
    if (asp->frames[i] == NULL) {
      for (size_t j = 0; j < i; j++) {
        sprite_destroy(asp->frames[j]);
      }
      free(asp->frames);
      free(asp);
      return NULL;
    }
  }

  asp->num_frames     = count;
  asp->curr_frame     = 0;
  asp->ticks_per_frame = ticks_per_frame == 0 ? 1 : ticks_per_frame;
  asp->ticks_left     = asp->ticks_per_frame;
  return asp;
}

void asprite_destroy(asprite_t *asp) {
  if (asp == NULL) {
    return;
  }
  for (size_t i = 0; i < asp->num_frames; i++) {
    sprite_destroy(asp->frames[i]);
  }
  free(asp->frames);
  free(asp);
}

int asprite_tick(asprite_t *asp, int16_t x, int16_t y) {
  return asprite_tick_scaled(asp, x, y, 1);
}

int asprite_tick_scaled(asprite_t *asp, int16_t x, int16_t y, uint8_t scale) {
  if (asp == NULL) {
    return 1;
  }

  asp->ticks_left--;
  if (asp->ticks_left == 0) {
    asp->curr_frame = (asp->curr_frame + 1) % asp->num_frames;
    asp->ticks_left = asp->ticks_per_frame;
  }

  return sprite_draw_scaled(asp->frames[asp->curr_frame], x, y, scale);
}

int asprite_draw(asprite_t *asp, int16_t x, int16_t y) {
  return asprite_draw_scaled(asp, x, y, 1);
}

int asprite_draw_scaled(asprite_t *asp, int16_t x, int16_t y, uint8_t scale) {
  if (asp == NULL) {
    return 1;
  }
  return sprite_draw_scaled(asp->frames[asp->curr_frame], x, y, scale);
}

void asprite_reset(asprite_t *asp) {
  if (asp == NULL) {
    return;
  }
  asp->curr_frame = 0;
  asp->ticks_left = asp->ticks_per_frame;
}
