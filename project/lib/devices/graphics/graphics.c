#include "graphics.h"
#include <math.h>
#include <stdlib.h>

vbe_mode_info_t  mode_info;
static char     *video_mem;
static uint8_t  *back_buffer  = NULL;
static uint8_t  *base_frame   = NULL;
static unsigned  bytes_per_pixel;

int (set_graphic_mode)(uint16_t mode) {
  reg86_t reg;
  memset(&reg, 0, sizeof(reg));
  reg.intno = 0x10;
  reg.ah    = 0x4F;
  reg.al    = 0x02;
  reg.bx    = mode | BIT(14);
  if (sys_int86(&reg) != 0) {
    return 1;
  }
  return 0;
}

int (set_frame_buffer)(uint16_t mode) {
  memset(&mode_info, 0, sizeof(mode_info));
  if (vbe_get_mode_info(mode, &mode_info)) {
    return 1;
  }
  bytes_per_pixel = (mode_info.BitsPerPixel + 7) / 8;
  unsigned int frame_size = mode_info.XResolution * mode_info.YResolution * bytes_per_pixel;

  struct minix_mem_range mr;
  mr.mr_base  = (phys_bytes) mode_info.PhysBasePtr;
  mr.mr_limit = mr.mr_base + frame_size;

  if (sys_privctl(SELF, SYS_PRIV_ADD_MEM, &mr)) {
    return 1;
  }
  video_mem = vm_map_phys(SELF, (void *) mr.mr_base, frame_size);
  if (video_mem == NULL) {
    return 1;
  }
  back_buffer = (uint8_t *) malloc(frame_size);
  if (back_buffer == NULL) {
    return 1;
  }
  memset(back_buffer, 0, frame_size);
  return 0;
}

int (vg_draw_pixel)(uint16_t x, uint16_t y, uint32_t color) {
  if (x >= mode_info.XResolution || y >= mode_info.YResolution) {
    return 1;
  }
  unsigned int index = (mode_info.XResolution * y + x) * bytes_per_pixel;
  if (bytes_per_pixel == 4) {
    *(uint32_t *) &back_buffer[index] = color;
  }
  else if (bytes_per_pixel == 3) {
    back_buffer[index] = color & 0xFF;
    back_buffer[index + 1] = (color >> 8) & 0xFF;
    back_buffer[index + 2] = (color >> 16) & 0xFF;
  }
  else {
    memcpy(&back_buffer[index], &color, bytes_per_pixel);
  }
  return 0;
}

int (vg_flip)(void) {
  unsigned int frame_size = mode_info.XResolution * mode_info.YResolution * bytes_per_pixel;
  memcpy(video_mem, back_buffer, frame_size);
  return 0;
}

void (vg_save_base_frame)(void) {
  unsigned int frame_size = mode_info.XResolution * mode_info.YResolution * bytes_per_pixel;
  if (base_frame == NULL) {
    base_frame = (uint8_t *) malloc(frame_size);
    if (base_frame == NULL) return;
  }
  memcpy(base_frame, back_buffer, frame_size);
}

void (vg_restore_base_frame)(void) {
  if (base_frame == NULL) return;
  unsigned int frame_size = mode_info.XResolution * mode_info.YResolution * bytes_per_pixel;
  memcpy(back_buffer, base_frame, frame_size);
}

int (vg_draw_hline)(uint16_t x, uint16_t y, uint16_t len, uint32_t color) {
  if (y >= mode_info.YResolution || x >= mode_info.XResolution) {
    return 1;
  }
  if (x + len > mode_info.XResolution) {
    len = mode_info.XResolution - x;
  }
  if (bytes_per_pixel == 4) {
    uint32_t *dst = (uint32_t *) (back_buffer + (mode_info.XResolution * y + x) * bytes_per_pixel);
    for (uint16_t i = 0; i < len; i++) {
      dst[i] = color;
    }
    return 0;
  }
  if (bytes_per_pixel == 3) {
    uint8_t b = color & 0xFF;
    uint8_t g = (color >> 8) & 0xFF;
    uint8_t r = (color >> 16) & 0xFF;
    uint8_t *dst = back_buffer + (mode_info.XResolution * y + x) * bytes_per_pixel;
    for (uint16_t i = 0; i < len; i++) {
      dst[0] = b;
      dst[1] = g;
      dst[2] = r;
      dst += 3;
    }
    return 0;
  }
  for (uint16_t i = 0; i < len; i++) {
    if (vg_draw_pixel(x + i, y, color)) {
      return 1;
    }
  }
  return 0;
}

int (vg_draw_rectangle)(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color) {
  if (x >= mode_info.XResolution || y >= mode_info.YResolution) {
    return 1;
  }
  if (x + width > mode_info.XResolution) {
    width = mode_info.XResolution - x;
  }
  if (y + height > mode_info.YResolution) {
    height = mode_info.YResolution - y;
  }

  if (bytes_per_pixel == 4) {
    for (uint16_t row = 0; row < height; row++) {
      uint32_t *dst = (uint32_t *) (back_buffer + (mode_info.XResolution * (y + row) + x) * bytes_per_pixel);
      for (uint16_t col = 0; col < width; col++) {
        dst[col] = color;
      }
    }
    return 0;
  }
  if (bytes_per_pixel == 3) {
    uint8_t b = color & 0xFF;
    uint8_t g = (color >> 8) & 0xFF;
    uint8_t r = (color >> 16) & 0xFF;
    for (uint16_t row = 0; row < height; row++) {
      uint8_t *dst = back_buffer + (mode_info.XResolution * (y + row) + x) * bytes_per_pixel;
      for (uint16_t col = 0; col < width; col++) {
        dst[0] = b;
        dst[1] = g;
        dst[2] = r;
        dst += 3;
      }
    }
    return 0;
  }

  for (uint16_t i = 0; i < height; i++) {
    if (vg_draw_hline(x, y + i, width, color)) {
      return 1;
    }
  }
  return 0;
}

int (vg_draw_translucent_rectangle)(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color, uint8_t alpha) {
  if (x >= mode_info.XResolution || y >= mode_info.YResolution) {
    return 1;
  }
  if (x + width > mode_info.XResolution) {
    width = mode_info.XResolution - x;
  }
  if (y + height > mode_info.YResolution) {
    height = mode_info.YResolution - y;
  }

  if (alpha == 0) return 0;
  if (alpha == 255) return vg_draw_rectangle(x, y, width, height, color);

  uint8_t ob = color & 0xFF;
  uint8_t og = (color >> 8) & 0xFF;
  uint8_t orr = (color >> 16) & 0xFF;

  uint8_t inv_alpha = 255 - alpha;

  for (uint16_t row = 0; row < height; row++) {
    uint8_t *dst = back_buffer + (mode_info.XResolution * (y + row) + x) * bytes_per_pixel;
    for (uint16_t col = 0; col < width; col++) {
      uint8_t db = 0, dg = 0, dr = 0;
      if (bytes_per_pixel >= 3) {
        db = dst[0];
        dg = dst[1];
        dr = dst[2];
      } else {
        uint32_t cur = 0;
        memcpy(&cur, dst, bytes_per_pixel);
        db = cur & 0xFF;
        dg = (cur >> 8) & 0xFF;
        dr = (cur >> 16) & 0xFF;
      }

      uint8_t rb = (uint8_t)((alpha * (uint16_t)ob + inv_alpha * (uint16_t)db) / 255);
      uint8_t rg = (uint8_t)((alpha * (uint16_t)og + inv_alpha * (uint16_t)dg) / 255);
      uint8_t rr = (uint8_t)((alpha * (uint16_t)orr + inv_alpha * (uint16_t)dr) / 255);

      dst[0] = rb;
      if (bytes_per_pixel >= 2) dst[1] = rg;
      if (bytes_per_pixel >= 3) dst[2] = rr;
      if (bytes_per_pixel == 4) dst[3] = 0xFF;

      dst += bytes_per_pixel;
    }
  }
  return 0;
}

unsigned (vg_bytes_per_pixel)(void) {
  return bytes_per_pixel;
}

uint8_t *(vg_back_buffer)(void) {
  return back_buffer;
}

/* Blit a full-screen-sized image (already in native pixel format, with the
   same width as the screen) into the back buffer, scrolled horizontally by
   `shift` pixels with wrap-around. Used for the scrolling menu background so
   the per-frame work is a couple of memcpy()s per row instead of a
   per-pixel scale/divide loop over the whole screen. */
int (vg_blit_bg_scroll)(const uint8_t *img, uint16_t shift) {
  if (img == NULL) {
    return 1;
  }
  uint16_t w   = mode_info.XResolution;
  uint16_t h   = mode_info.YResolution;
  unsigned bpp = bytes_per_pixel;
  unsigned row_bytes = (unsigned) w * bpp;

  shift %= w;
  unsigned head_bytes = (unsigned) shift * bpp;        /* wrapped columns 0..shift-1 */
  unsigned tail_bytes = row_bytes - head_bytes;        /* columns shift..w-1 */

  for (uint16_t row = 0; row < h; row++) {
    const uint8_t *src = img + (unsigned) row * row_bytes;
    uint8_t       *dst = back_buffer + (unsigned) row * row_bytes;
    memcpy(dst, src + head_bytes, tail_bytes);
    memcpy(dst + tail_bytes, src, head_bytes);
  }
  return 0;
}

int (print_xpm)(xpm_map_t xpm, uint16_t x, uint16_t y) {
  xpm_image_t img;
  uint8_t *colors = xpm_load(xpm, XPM_INDEXED, &img);
  if (colors == NULL) {
    return 1;
  }
  for (int h = 0; h < img.height; h++) {
    for (int w = 0; w < img.width; w++) {
      if (vg_draw_pixel(x + w, y + h, *colors++)) {
        return 1;
      }
    }
  }
  return 0;
}

int (normalize_color)(uint32_t color, uint32_t *new_color) {
  *new_color = (mode_info.BitsPerPixel == 32) ? color : color & (BIT(mode_info.BitsPerPixel) - 1);
  return 0;
}

uint32_t (direct_mode)(uint32_t Rv, uint32_t Gv, uint32_t Bv) {
  return (Rv << mode_info.RedFieldPosition) |
         (Gv << mode_info.GreenFieldPosition) |
         (Bv << mode_info.BlueFieldPosition);
}
