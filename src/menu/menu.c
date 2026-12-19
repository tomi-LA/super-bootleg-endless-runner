#include "menu.h"
#include "font.h"
#include "graphics.h"
#include "sprite.h"
#include "rtc.h"
#include "world.h"
#include <stdlib.h>
#include "../../assets/backgrounds/background.xpm"
#include "../../assets/sprites/player1_1_forward.xpm"
#include "../../assets/sprites/player1_2_forward.xpm"

/* Button labels */
static const char *btn_labels[MENU_BTN_COUNT] = {
    "START",
    "SETTINGS",
    "EXIT"
};

static void menu_draw_background(void);

static int selected_btn = 0;

static int16_t cursor_x = 0;
static int16_t cursor_y = 0;

/* Settings screen */
static int menu_mode = 0;  /* 0 = main, 1 = settings */

static const char *difficulty_names[] = { "EASY", "MEDIUM", "HARD" };
#define DIFFICULTY_COUNT 3

static uint8_t *bg_pixmap = NULL;
static uint16_t bg_width = 0;
static uint16_t bg_height = 0;

/* Background pre-scaled to screen resolution in native pixel format. Built
   once in menu_init so the per-frame draw is just a fast horizontal-scroll
   blit instead of a full-screen scale/divide loop (removes the menu lag). */
static uint8_t *bg_scaled = NULL;

static uint16_t btn_width   = 0;
static uint16_t btn_height  = 0;
static uint16_t btn_spacing = 0;
static uint8_t  font_scale  = 1;
static uint16_t panel_x     = 0;
static uint16_t panel_y     = 0;

static asprite_t *player_anim = NULL;
static uint16_t   player_width = 0;
static uint16_t   player_height = 0;

#define MENU_PLAYER_SCALE 3

static uint16_t bg_offset = 0;
static int16_t  menu_player_x = 0;
static int16_t  menu_player_y = 0;
static int16_t  menu_player_ground_y = 0;
static int16_t  menu_player_vel_y = -10;
static uint8_t  menu_tick = 0;


void menu_init(void){

    if (bg_pixmap != NULL){
        free(bg_pixmap);
        bg_pixmap = NULL;
    }
    if (bg_scaled != NULL){
        free(bg_scaled);
        bg_scaled = NULL;
    }

    xpm_image_t img;
    bg_pixmap = xpm_load((xpm_map_t) background, XPM_8_8_8_8, &img);
    bg_width = bg_pixmap != NULL ? img.width : 0;
    bg_height = bg_pixmap != NULL ? img.height : 0;

    asprite_destroy(player_anim);
    xpm_map_t player_frames[2] = {
        (xpm_map_t) player1_1_forward,
        (xpm_map_t) player1_2_forward
    };
    player_anim = asprite_create(player_frames, 2, 10);
    if (player_anim != NULL && player_anim->frames[0] != NULL){
        player_width = player_anim->frames[0]->width;
        player_height = player_anim->frames[0]->height;
    }
    else {
        player_width = 0;
        player_height = 0;
    }

    uint16_t sw = mode_info.XResolution;
    uint16_t sh = mode_info.YResolution;

    /* Pre-scale the background to screen resolution in native pixel format.
       This heavy loop runs once here instead of every frame. */
    if (bg_pixmap != NULL && bg_width > 0 && bg_height > 0){
        unsigned bpp = vg_bytes_per_pixel();
        bg_scaled = (uint8_t *) malloc((unsigned) sw * sh * bpp);
        if (bg_scaled != NULL){
            for (uint16_t sy = 0; sy < sh; sy++){
                uint16_t src_y = sy * bg_height / sh;
                for (uint16_t sx = 0; sx < sw; sx++){
                    uint16_t src_x = sx * bg_width / sw;
                    int sidx = (src_y * bg_width + src_x) * 4;
                    unsigned o = ((unsigned) sy * sw + sx) * bpp;
                    bg_scaled[o] = bg_pixmap[sidx + 0];            /* B */
                    if (bpp >= 2) bg_scaled[o + 1] = bg_pixmap[sidx + 1]; /* G */
                    if (bpp >= 3) bg_scaled[o + 2] = bg_pixmap[sidx + 2]; /* R */
                    if (bpp == 4) bg_scaled[o + 3] = 0;
                }
            }
        }
    }

    btn_width = sw / MENU_BTN_WIDTH_RATIO;
    btn_height = sh / MENU_BTN_HEIGHT_RATIO;
    btn_spacing = sh / MENU_BTN_SPACING_RATIO;
    font_scale = sw / (MENU_FONT_SCALE_RATIO * FONT_CHAR_WIDTH);

    if (font_scale < 1){
        font_scale = 1;
    }

    panel_x = (sw - btn_width) / 2;
    panel_y = (sh / 2) - ((MENU_BTN_COUNT * (btn_height + btn_spacing)) / 2);

    selected_btn = 0;
    cursor_x = sw / 2;
    cursor_y = sh / 2;
    menu_mode = 0;

    bg_offset = 0;
    menu_player_x = sw / 8;
    uint16_t menu_player_draw_height = player_height != 0 ? player_height * MENU_PLAYER_SCALE : 42;
    menu_player_ground_y = GROUND_Y(sh) - menu_player_draw_height;
    menu_player_y = menu_player_ground_y;
    menu_player_vel_y = -10;
    menu_tick = 0;
}

static void menu_draw_background(void){
    if (bg_scaled == NULL){
        return;
    }
    vg_blit_bg_scroll(bg_scaled, bg_offset);
}

static void menu_draw_clock(void){
    uint8_t h, m, s, y, mo, d;
    if (rtc_read_time(&h, &m, &s) != 0) return;
    if (rtc_read_date(&y, &mo, &d) != 0) return;

    char time_str[9];
    time_str[0] = '0' + h / 10; time_str[1] = '0' + h % 10;
    time_str[2] = ':';
    time_str[3] = '0' + m / 10; time_str[4] = '0' + m % 10;
    time_str[5] = ':';
    time_str[6] = '0' + s / 10; time_str[7] = '0' + s % 10;
    time_str[8] = '\0';

    char date_str[9];
    date_str[0] = '0' + d / 10; date_str[1] = '0' + d % 10;
    date_str[2] = '/';
    date_str[3] = '0' + mo / 10; date_str[4] = '0' + mo % 10;
    date_str[5] = '/';
    date_str[6] = '0' + y / 10; date_str[7] = '0' + y % 10;
    date_str[8] = '\0';

    uint16_t sw     = mode_info.XResolution;
    uint16_t margin = sw / 40;

    uint16_t tw = font_string_width(time_str, 1);
    font_draw_string(time_str, sw - tw - margin, margin, 1, 0xFFFFFF);

    uint16_t dw = font_string_width(date_str, 1);
    font_draw_string(date_str, sw - dw - margin, margin + FONT_CHAR_HEIGHT + 2, 1, 0xBBBBBB);
}

static void menu_update_scene(void){
    menu_tick++;

    if (bg_scaled != NULL && menu_tick % 3 == 0){
        bg_offset = (bg_offset + 1) % mode_info.XResolution;
    }

    menu_player_vel_y += 1;
    menu_player_y += menu_player_vel_y;

    if (menu_player_y >= menu_player_ground_y){
        menu_player_y = menu_player_ground_y;
        menu_player_vel_y = -11;
    }
}

static void menu_draw_player(void){
    if (player_anim == NULL || player_width == 0 || player_height == 0){
        vg_draw_rectangle((uint16_t) menu_player_x,
                          (uint16_t) menu_player_y,
                          42,
                          42,
                          0x5AD28C);
        vg_draw_rectangle((uint16_t) menu_player_x + 10,
                          (uint16_t) menu_player_y + 10,
                          8,
                          8,
                          0x434A5F);
        vg_draw_rectangle((uint16_t) menu_player_x + 25,
                          (uint16_t) menu_player_y + 10,
                          8,
                          8,
                          0x434A5F);
        return;
    }

    asprite_tick_scaled(player_anim, menu_player_x, menu_player_y, MENU_PLAYER_SCALE);
}

/*static void menu_draw_overlay(void){
    uint16_t sw = mode_info.XResolution;
    uint16_t sh = mode_info.YResolution;

    vg_draw_rectangle(0, 0, sw, sh, 0x111111);
}*/

static void menu_draw_button(int idx){
    uint16_t x = panel_x;
    uint16_t y = panel_y + idx * (btn_height + btn_spacing);

    bool is_selected = (idx == selected_btn);

    uint32_t bg_color = is_selected ? 
                        MENU_COLOR_BTN_SELECTED : 
                        MENU_COLOR_BTN_NORMAL;
    vg_draw_rectangle(x, y, btn_width, btn_height, bg_color);

    if (is_selected){
        vg_draw_hline(x, y, btn_width, MENU_COLOR_BTN_BORDER);
        vg_draw_hline(x, y + btn_height - 1, btn_width, MENU_COLOR_BTN_BORDER);
        for (uint16_t i = 0; i < btn_height; i++){
            vg_draw_pixel(x, y + i, MENU_COLOR_BTN_BORDER);
        }
        for (uint16_t i = 0; i < btn_height; i++){
            vg_draw_pixel(x + btn_width - 1, y + i, MENU_COLOR_BTN_BORDER);
        }
    }

    uint32_t text_color = is_selected ? 
                        MENU_COLOR_TEXT_ACTIVE : 
                        MENU_COLOR_TEXT;
    uint16_t label_w = font_string_width(btn_labels[idx], font_scale);
    uint16_t label_x = x + (btn_width - label_w) / 2;
    uint16_t label_y = y + (btn_height - FONT_CHAR_HEIGHT * font_scale) / 2;
    font_draw_string(btn_labels[idx], label_x, label_y, font_scale, text_color);

    if (is_selected){
        font_draw_char('>', x + btn_width / 8, label_y, font_scale, MENU_COLOR_BTN_BORDER);
    }
}

static void menu_draw_buttons(void){
    for (int i = 0; i < MENU_BTN_COUNT; i++){
        menu_draw_button(i);
    }
}

static void menu_draw_title(void){
    const char *title = "SUPER BOOTLEG";
    uint8_t title_scale = font_scale + 1;
    uint16_t title_w = font_string_width(title, title_scale);
    uint16_t title_x = (mode_info.XResolution - title_w) / 2;
    uint16_t title_y = panel_y - (FONT_CHAR_HEIGHT * title_scale) * 2;

    font_draw_string(title, title_x, title_y, title_scale, MENU_COLOR_TITLE);
}

static void menu_draw_cursor(void){
    uint8_t size = 5;
    uint32_t color = MENU_COLOR_CURSOR;

    for (int i = -size; i <= size; i++){
        vg_draw_pixel(cursor_x + i, cursor_y, color);
        vg_draw_pixel(cursor_x, cursor_y + i, color);
    }
    vg_draw_pixel(cursor_x, cursor_y, color);
}

static void settings_draw(void) {
    menu_draw_background();
    menu_draw_player();

    uint16_t sw = mode_info.XResolution;
    uint16_t sh = mode_info.YResolution;

    /* Title */
    const char *title  = "SETTINGS";
    uint8_t  tscale    = font_scale + 1;
    uint16_t tw        = font_string_width(title, tscale);
    uint16_t title_y   = panel_y - FONT_CHAR_HEIGHT * tscale * 2;
    font_draw_string(title, (sw - tw) / 2, title_y, tscale, MENU_COLOR_TITLE);

    /* Difficulty selector  "< EASY >" */
    uint8_t  diff      = world_get_difficulty();
    const char *val    = difficulty_names[diff];
    uint8_t  sel_scale = font_scale;
    uint16_t arrow_w   = FONT_CHAR_WIDTH  * sel_scale;
    uint16_t arrow_h   = FONT_CHAR_HEIGHT * sel_scale;
    uint16_t val_w     = font_string_width(val, sel_scale);
    uint16_t gap       = sw / 30;
    uint16_t row_w     = arrow_w + gap + val_w + gap + arrow_w;
    uint16_t row_x     = (sw - row_w) / 2;
    uint16_t row_y     = sh / 2 - arrow_h / 2;

    /* "DIFFICULTY" label above */
    const char *lbl    = "DIFFICULTY";
    uint16_t lbl_w     = font_string_width(lbl, 1);
    font_draw_string(lbl, (sw - lbl_w) / 2, row_y - FONT_CHAR_HEIGHT * 2, 1, MENU_COLOR_TEXT);

    /* Left arrow */
    uint32_t lcol = (diff > 0) ? MENU_COLOR_BTN_BORDER : 0xAAAAAA;
    font_draw_char('<', row_x, row_y, sel_scale, lcol);

    /* Value */
    font_draw_string(val, row_x + arrow_w + gap, row_y, sel_scale, 0xFFFFFF);

    /* Right arrow */
    uint32_t rcol = (diff < DIFFICULTY_COUNT - 1) ? MENU_COLOR_BTN_BORDER : 0xAAAAAA;
    font_draw_char('>', row_x + arrow_w + gap + val_w + gap, row_y, sel_scale, rcol);

    /* BACK button */
    uint16_t back_y = panel_y + (uint16_t)(MENU_BTN_COUNT) * (btn_height + btn_spacing);
    vg_draw_rectangle(panel_x, back_y, btn_width, btn_height, MENU_COLOR_BTN_SELECTED);
    const char *back_lbl = "BACK";
    uint16_t   back_lw   = font_string_width(back_lbl, font_scale);
    font_draw_string(back_lbl,
                     panel_x + (btn_width  - back_lw)               / 2,
                     back_y  + (btn_height - FONT_CHAR_HEIGHT * font_scale) / 2,
                     font_scale, MENU_COLOR_TEXT_ACTIVE);

    menu_draw_clock();
    menu_draw_cursor();
}

static void menu_draw(void){
    menu_draw_background();
    menu_draw_player();
    menu_draw_buttons();
    menu_draw_title();
    menu_draw_clock();
    menu_draw_cursor();
}

void menu_on_tick(app_state_t *state){
    (void) state;
    menu_update_scene();
    if (menu_mode == 1)
        settings_draw();
    else
        menu_draw();
    vg_flip();
}

void menu_on_key(uint8_t scancode, app_state_t *state){
    if (menu_mode == 1) {
        uint8_t diff = world_get_difficulty();
        switch (scancode) {
            case KEY_LEFT_ARROW:
            case KEY_A:
                if (diff > 0) world_set_difficulty(diff - 1);
                break;
            case KEY_RIGHT_ARROW:
            case KEY_D:
                if (diff < DIFFICULTY_COUNT - 1) world_set_difficulty(diff + 1);
                break;
            case KEY_ENTER:
            case KEY_SPACE:
            case BREAK_ESC:
                menu_mode = 0;
                break;
            default:
                break;
        }
        return;
    }

    switch(scancode){
        case KEY_UP_ARROW:
        case KEY_W:
            selected_btn--;
            if (selected_btn < 0){
                selected_btn = MENU_BTN_COUNT - 1;
            }
            break;
        case KEY_DOWN_ARROW:
        case KEY_S:
            selected_btn++;
            if (selected_btn >= MENU_BTN_COUNT){
                selected_btn = 0;
            }
            break;
        case KEY_ENTER:
        case KEY_SPACE:
            switch(selected_btn){
                case MENU_BTN_START:
                    *state = STATE_GAME;
                    break;
                case MENU_BTN_SETTINGS:
                    menu_mode = 1;
                    break;
                case MENU_BTN_EXIT:
                    *state = STATE_EXIT;
                    break;
            }
            break;
        case BREAK_ESC:
            *state = STATE_EXIT;
            break;
        default:
            break;
    }
}

void menu_on_mouse(struct packet *pkt, app_state_t *state){
    cursor_x += pkt->delta_x;
    cursor_y -= pkt->delta_y;

    if (cursor_x < 0) cursor_x = 0;
    if (cursor_y < 0) cursor_y = 0;
    if (cursor_x >= (int16_t) mode_info.XResolution) cursor_x = mode_info.XResolution - 1;
    if (cursor_y >= (int16_t) mode_info.YResolution) cursor_y = mode_info.YResolution - 1;

    if (menu_mode == 1) {
        if (!pkt->lb) return;

        uint16_t sw       = mode_info.XResolution;
        uint16_t sh       = mode_info.YResolution;
        uint8_t  diff     = world_get_difficulty();
        uint8_t  sel_scale = font_scale;
        uint16_t arrow_w  = FONT_CHAR_WIDTH  * sel_scale;
        uint16_t arrow_h  = FONT_CHAR_HEIGHT * sel_scale;
        uint16_t val_w    = font_string_width(difficulty_names[diff], sel_scale);
        uint16_t gap      = sw / 30;
        uint16_t row_w    = arrow_w + gap + val_w + gap + arrow_w;
        uint16_t row_x    = (sw - row_w) / 2;
        uint16_t row_y    = sh / 2 - arrow_h / 2;

        /* Left arrow hit */
        if (cursor_x >= row_x && cursor_x <= row_x + arrow_w &&
            cursor_y >= row_y && cursor_y <= row_y + arrow_h) {
            if (diff > 0) world_set_difficulty(diff - 1);
            return;
        }
        /* Right arrow hit */
        uint16_t rarrow_x = row_x + arrow_w + gap + val_w + gap;
        if (cursor_x >= rarrow_x && cursor_x <= rarrow_x + arrow_w &&
            cursor_y >= row_y    && cursor_y <= row_y    + arrow_h) {
            if (diff < DIFFICULTY_COUNT - 1) world_set_difficulty(diff + 1);
            return;
        }
        /* BACK button hit */
        uint16_t back_y = panel_y + (uint16_t)(MENU_BTN_COUNT) * (btn_height + btn_spacing);
        if (cursor_x >= panel_x && cursor_x <= panel_x + btn_width &&
            cursor_y >= back_y  && cursor_y <= back_y  + btn_height) {
            menu_mode = 0;
        }
        return;
    }

    for (int i = 0; i < MENU_BTN_COUNT; i++){
        uint16_t bx = panel_x;
        uint16_t by = panel_y + i * (btn_height + btn_spacing);

        if (cursor_x >= bx && cursor_x <= bx + btn_width && cursor_y >= by && cursor_y <= by + btn_height){
            selected_btn = i;
            break;
        }
    }

    if (pkt->lb){
        switch (selected_btn){
            case MENU_BTN_START:
                *state = STATE_GAME;
                break;
            case MENU_BTN_SETTINGS:
                menu_mode = 1;
                break;
            case MENU_BTN_EXIT:
                *state = STATE_EXIT;
                break;
        }
    }
}

void menu_destroy(void){
    if (bg_pixmap != NULL){
        free(bg_pixmap);
        bg_pixmap = NULL;
    }
    if (bg_scaled != NULL){
        free(bg_scaled);
        bg_scaled = NULL;
    }
    asprite_destroy(player_anim);
    player_anim = NULL;
}
