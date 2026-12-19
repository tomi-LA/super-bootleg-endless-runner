#ifndef _GRAPHICS_H_
#define _GRAPHICS_H_

#include <lcom/lcf.h>
#include "VBE.h"

extern vbe_mode_info_t mode_info;

int      (set_graphic_mode)(uint16_t mode);
int      (set_frame_buffer)(uint16_t mode);
int      (vg_flip)(void);
void     (vg_save_base_frame)(void);
void     (vg_restore_base_frame)(void);
int      (vg_draw_pixel)(uint16_t x, uint16_t y, uint32_t color);
int      (vg_draw_hline)(uint16_t x, uint16_t y, uint16_t len, uint32_t color);
int      (vg_draw_rectangle)(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color);
int      (vg_draw_translucent_rectangle)(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color, uint8_t alpha);
int      (print_xpm)(xpm_map_t xpm, uint16_t x, uint16_t y);
unsigned (vg_bytes_per_pixel)(void);
uint8_t *(vg_back_buffer)(void);
int      (vg_blit_bg_scroll)(const uint8_t *img, uint16_t shift);
int      (normalize_color)(uint32_t color, uint32_t *new_color);
uint32_t (direct_mode)(uint32_t R, uint32_t G, uint32_t B);

#endif
