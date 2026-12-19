#include "game.h"
#include "player.h"
#include "world.h"
#include "sprite.h"
#include "font.h"
#include "graphics.h"
#include "timer.h"
#include "rtc.h"

#include "../../assets/sprites/obstacle1.xpm"
#include "../../assets/sprites/player1_1_forward.xpm"
#include "../../assets/sprites/player1_1_backwards.xpm"
#include "../../assets/sprites/player1_2_forward.xpm"
#include "../../assets/sprites/player1_2_backwards.xpm"

/* Sprites owned by game.c */
static sprite_t  *hay_sprite          = NULL;
static asprite_t *run_anim_forward    = NULL;
static asprite_t *run_anim_backwards  = NULL;
static asprite_t *jump_anim_forward   = NULL;
static asprite_t *jump_anim_backwards = NULL;


/* Game over state */
static bool     game_over      = false;
static int      gameover_sel   = 0;  /* 0 = play again, 1 = back to menu */

/* High score — persists for the whole session */
static uint32_t high_score     = 0;
static bool     is_new_record  = false;
static uint8_t  record_h       = 0;
static uint8_t  record_m       = 0;

/* Horizontal input state so opposing keys don't cancel each other incorrectly */
static bool left_held  = false;
static bool right_held = false;

#define GAMEOVER_BTN_COUNT 2
static const char *gameover_labels[GAMEOVER_BTN_COUNT] = {
  "PLAY AGAIN",
  "BACK TO MENU"
};

/* Input / pause state */
static int  pause_sel  = 0; /* 0 = Resume, 1 = Main Menu */

/* Mouse cursor for menus inside game state */
static int16_t game_cursor_x = 0;
static int16_t game_cursor_y = 0;

static void game_draw_cursor(void);

void game_init(void) {
  game_over     = false;
  gameover_sel  = 0;
  is_new_record = false;
  /* Ensure assets are loaded (safe to call multiple times) */
  if (hay_sprite == NULL || run_anim_forward == NULL || jump_anim_forward == NULL || run_anim_backwards == NULL || jump_anim_backwards == NULL) {
    xpm_map_t run_forward_frames[2] = {
      (xpm_map_t) player1_1_forward,
      (xpm_map_t) player1_2_forward
    };

    xpm_map_t run_backwards_frames[2] = {
      (xpm_map_t) player1_1_backwards,
      (xpm_map_t) player1_2_backwards
    };

    xpm_map_t jump_forward_frames[1] = {
      (xpm_map_t) player1_1_forward
    };

    xpm_map_t jump_backwards_frames[1] = {
      (xpm_map_t) player1_1_backwards
    };

    hay_sprite = sprite_create((xpm_map_t) obstacle1);
    run_anim_forward     = asprite_create(run_forward_frames, 2, 8);
    run_anim_backwards   = asprite_create(run_backwards_frames, 2, 8);
    jump_anim_forward    = asprite_create(jump_forward_frames, 1, 1);
    jump_anim_backwards  = asprite_create(jump_backwards_frames, 1, 1);
  }

  player_init(run_anim_forward, jump_anim_forward, run_anim_backwards, jump_anim_backwards);
  world_init(hay_sprite);
  left_held  = false;
  right_held = false;
  pause_sel  = 0;

  /* Initialize menu cursor to center of screen */
  game_cursor_x = mode_info.XResolution / 2;
  game_cursor_y = mode_info.YResolution / 2;
}

/* Draw HUD — score top left */
static void game_draw_hud(void) {
  char score_str[16];
  uint32_t score = player_get()->score;

  /* Build score string manually — no printf to screen */
  int i = 0;
  score_str[i++] = 'S';
  score_str[i++] = 'C';
  score_str[i++] = 'O';
  score_str[i++] = 'R';
  score_str[i++] = 'E';
  score_str[i++] = ':';
  score_str[i++] = ' ';

  /* Convert score to digits */
  char digits[10];
  int  d = 0;
  if (score == 0) {
    digits[d++] = '0';
  } else {
    uint32_t tmp = score;
    while (tmp > 0) {
      digits[d++] = '0' + (tmp % 10);
      tmp /= 10;
    }
    /* Reverse digits */
    for (int l = 0, r = d - 1; l < r; l++, r--) {
      char t = digits[l]; digits[l] = digits[r]; digits[r] = t;
    }
  }
  for (int j = 0; j < d; j++) {
    score_str[i++] = digits[j];
  }
  score_str[i] = '\0';

  uint16_t margin = mode_info.XResolution / 40;
  font_draw_string(score_str, margin, margin, 1, 0xFFFFFF);
}

/* Builds "LABEL: N" into buf — no printf needed. */
static void build_score_str(char *buf, const char *label, uint32_t val) {
  int i = 0;
  for (const char *p = label; *p; p++) buf[i++] = *p;
  buf[i++] = ':'; buf[i++] = ' ';
  char digits[10]; int d = 0;
  if (val == 0) { digits[d++] = '0'; }
  else {
    uint32_t tmp = val;
    while (tmp > 0) { digits[d++] = '0' + (tmp % 10); tmp /= 10; }
    for (int l = 0, r = d - 1; l < r; l++, r--) { char t = digits[l]; digits[l] = digits[r]; digits[r] = t; }
  }
  for (int j = 0; j < d; j++) buf[i++] = digits[j];
  buf[i] = '\0';
}

/* Draw game over screen */
static void game_draw_gameover(void) {
  uint16_t sw = mode_info.XResolution;
  uint16_t sh = mode_info.YResolution;

  /* Dark overlay */
  vg_draw_rectangle(0, 0, sw, sh, 0x111111);

  /* Title */
  const char *title    = "GAME OVER";
  uint8_t  title_scale = 3;
  uint16_t title_w     = font_string_width(title, title_scale);
  uint16_t title_x     = (sw - title_w) / 2;
  uint16_t title_y     = sh / 5;
  font_draw_string(title, title_x, title_y, title_scale, 0xFF0000);

  uint16_t line_h  = FONT_CHAR_HEIGHT * 2 + 6;
  uint16_t block_y = sh * 2 / 5;

  /* Score */
  char score_str[32];
  build_score_str(score_str, "SCORE", player_get()->score);
  uint16_t score_w = font_string_width(score_str, 2);
  font_draw_string(score_str, (sw - score_w) / 2, block_y, 2, 0xFFFFFF);

  /* High score */
  char best_str[32];
  build_score_str(best_str, "BEST", high_score);
  uint16_t best_w    = font_string_width(best_str, 2);
  uint32_t best_col  = is_new_record ? 0xFFD700 : 0xAAAAAA;
  font_draw_string(best_str, (sw - best_w) / 2, block_y + line_h, 2, best_col);

  /* New record banner */
  if (is_new_record) {
    const char *rec = "** NEW RECORD! **";
    uint32_t rec_col = (timer_counter / 15) % 2 == 0 ? 0xFFD700 : 0xFF8C00;
    uint16_t rec_w   = font_string_width(rec, 2);
    font_draw_string(rec, (sw - rec_w) / 2, block_y + line_h * 2, 2, rec_col);

    /* RTC timestamp */
    char time_str[13];
    time_str[0] = 'S'; time_str[1] = 'e'; time_str[2] = 't';
    time_str[3] = ' '; time_str[4] = 'a'; time_str[5] = 't';
    time_str[6] = ' ';
    time_str[7]  = '0' + record_h / 10; time_str[8]  = '0' + record_h % 10;
    time_str[9]  = ':';
    time_str[10] = '0' + record_m / 10; time_str[11] = '0' + record_m % 10;
    time_str[12] = '\0';
    uint16_t tw = font_string_width(time_str, 1);
    font_draw_string(time_str, (sw - tw) / 2, block_y + line_h * 2 + FONT_CHAR_HEIGHT * 2 + 4, 1, 0x888888);
  }

  /* Buttons */
  uint16_t btn_h   = sh / 12;
  uint16_t btn_w   = sw / 3;
  uint16_t btn_x   = (sw - btn_w) / 2;
  uint16_t start_y = sh * 2 / 3;

  for (int b = 0; b < GAMEOVER_BTN_COUNT; b++) {
    uint16_t btn_y    = start_y + b * (btn_h + sh / 30);
    bool is_selected  = (b == gameover_sel);

    uint32_t bg_col = is_selected ? 0x5AA01E : 0x325A14;
    vg_draw_rectangle(btn_x, btn_y, btn_w, btn_h, bg_col);

    if (is_selected) {
      vg_draw_hline(btn_x, btn_y, btn_w, 0xF5D020);
      vg_draw_hline(btn_x, btn_y + btn_h - 1, btn_w, 0xF5D020);
      for (uint16_t p = 0; p < btn_h; p++) {
        vg_draw_pixel(btn_x, btn_y + p, 0xF5D020);
        vg_draw_pixel(btn_x + btn_w - 1, btn_y + p, 0xF5D020);
      }
    }

    uint32_t txt_col = is_selected ? 0xFFFFFF : 0xD0F0A0;
    uint16_t lw  = font_string_width(gameover_labels[b], 1);
    uint16_t lx  = btn_x + (btn_w - lw) / 2;
    uint16_t ly  = btn_y + (btn_h - FONT_CHAR_HEIGHT) / 2;
    font_draw_string(gameover_labels[b], lx, ly, 1, txt_col);
  }

  game_draw_cursor();
}

/* Draw the mouse cursor for the in-game menus (pause / game over) */
static void game_draw_cursor(void) {
  uint8_t  size  = 5;
  uint32_t color = 0xFFFFFF;

  for (int i = -size; i <= size; i++) {
    vg_draw_pixel(game_cursor_x + i, game_cursor_y, color);
    vg_draw_pixel(game_cursor_x, game_cursor_y + i, color);
  }
  vg_draw_pixel(game_cursor_x, game_cursor_y, color);
}

static void game_draw_pause_menu(void) {
  uint16_t sw = mode_info.XResolution;
  uint16_t sh = mode_info.YResolution;

  /* Semi-transparent overlay so the game state remains visible */
  vg_draw_translucent_rectangle(0, 0, sw, sh, 0x000000, 0x88);

  /* Menu box */
  uint16_t box_w = sw / 3;
  uint16_t box_h = sh / 6;
  uint16_t box_x = (sw - box_w) / 2;
  uint16_t box_y = (sh - box_h) / 2;
  vg_draw_rectangle(box_x, box_y, box_w, box_h, 0x202020);

  const char *labels[2] = { "RESUME", "MAIN MENU" };
  for (int b = 0; b < 2; b++) {
    bool is_selected = (b == pause_sel);
    uint16_t btn_h = box_h / 2;
    uint16_t btn_w = box_w - (sw / 40);
    uint16_t btn_x = box_x + (sw / 80);
    uint16_t btn_y = box_y + b * (btn_h) + (box_h - 2 * btn_h) / 2;

    uint32_t bg_col = is_selected ? 0x5AA01E : 0x325A14;
    vg_draw_rectangle(btn_x, btn_y, btn_w, btn_h, bg_col);

    uint16_t lw = font_string_width(labels[b], 1);
    uint16_t lx = btn_x + (btn_w - lw) / 2;
    uint16_t ly = btn_y + (btn_h - FONT_CHAR_HEIGHT) / 2;
    uint32_t txt_col = is_selected ? 0xFFFFFF : 0xD0F0A0;
    font_draw_string(labels[b], lx, ly, 1, txt_col);
  }

  game_draw_cursor();
}

static void game_update_horizontal_input(uint8_t scancode) {
  bool make = !(scancode & 0x80);
  uint8_t key = scancode & 0x7F;

  if (key == KEY_A || key == KEY_LEFT_ARROW) {
    left_held = make;
    if (make) {
      player_move_left();
    } else if (right_held) {
      player_move_right();
    } else {
      player_stop_x();
    }
  } else if (key == KEY_D || key == KEY_RIGHT_ARROW) {
    right_held = make;
    if (make) {
      player_move_right();
    } else if (left_held) {
      player_move_left();
    } else {
      player_stop_x();
    }
  }
}

void game_on_tick(app_state_t *state) {
  if (game_over) {
    game_draw_gameover();
    vg_flip();
    return;
  }

  if (*state == STATE_PAUSE) {
    /* Do not update game logic while paused — just redraw current frame */
    world_draw();
    player_draw();
    game_draw_hud();
    game_draw_pause_menu();
    vg_flip();
    return;
  }

  world_update(state);

  if (*state == STATE_GAMEOVER) {
    if (!game_over) {
      uint32_t score = player_get()->score;
      if (score > high_score) {
        high_score    = score;
        is_new_record = true;
        uint8_t sec;
        rtc_read_time(&record_h, &record_m, &sec);
      } else {
        is_new_record = false;
      }
      game_over = true;
    }
    game_draw_gameover();
    vg_flip();
    return;
  }

  player_update(state);
  world_draw();
  player_draw();
  game_draw_hud();
  vg_flip();
}

void game_on_key(uint8_t scancode, app_state_t *state) {
  if (game_over) {
    switch (scancode) {
      case KEY_UP_ARROW:
        gameover_sel = 0;
        break;
      case KEY_DOWN_ARROW:
        gameover_sel = 1;
        break;
      case KEY_ENTER:
      case KEY_SPACE:
        if (gameover_sel == 0) {
          /* Restart the game cleanly */
          game_over = false;
          game_init();
          *state = STATE_GAME;
        } else {
          *state = STATE_MENU;
        }
        break;
      case KEY_W:
        gameover_sel = 0;
        break;
      case KEY_S:
        gameover_sel = 1;
        break;
      case BREAK_ESC:
        *state = STATE_MENU;
        break;
      default:
        break;
    }
    return;
  }

  /* In-game and pause controls */
  switch (scancode) {
    case KEY_UP_ARROW:
    case KEY_SPACE:
    case KEY_W:
      if (*state == STATE_PAUSE) {
        pause_sel = 0;
      } else if (*state == STATE_GAME) {
        player_jump();
      }
      break;
    case KEY_DOWN_ARROW:
    case KEY_S:
      if (*state == STATE_PAUSE) {
        pause_sel = 1;
      } else if (*state == STATE_GAME) {
        player_fast_fall();
      }
      break;
    case KEY_LEFT_ARROW:
    case KEY_A:
      if (*state == STATE_GAME) {
        game_update_horizontal_input(scancode);
      }
      break;
    case KEY_RIGHT_ARROW:
    case KEY_D:
      if (*state == STATE_GAME) {
        game_update_horizontal_input(scancode);
      }
      break;
    case KEY_ESC:
    case KEY_P:
      if (*state == STATE_GAME) {
        *state = STATE_PAUSE;
        pause_sel = 0;
      } else if (*state == STATE_PAUSE) {
        *state = STATE_GAME;
      }
      break;
    default:
      if (scancode & 0x80) {
        if (*state == STATE_GAME) {
          game_update_horizontal_input(scancode);
        }
      } else {
        if (*state == STATE_PAUSE) {
          if (scancode == KEY_ENTER) {
            if (pause_sel == 0) {
              *state = STATE_GAME;
            } else {
              *state = STATE_MENU;
            }
          } else if (scancode == KEY_UP_ARROW || scancode == KEY_W) {
            pause_sel = 0;
          } else if (scancode == KEY_DOWN_ARROW || scancode == KEY_S) {
            pause_sel = 1;
          } else if (scancode == KEY_ESC || scancode == KEY_P) {
            *state = STATE_GAME;
          }
        }
      }
      break;
  }
}

void game_on_mouse(struct packet *pkt, app_state_t *state) {
  /* Update cursor position */
  game_cursor_x += pkt->delta_x;
  game_cursor_y -= pkt->delta_y;

  /* Clamp to screen */
  if (game_cursor_x < 0) game_cursor_x = 0;
  if (game_cursor_y < 0) game_cursor_y = 0;
  if (game_cursor_x >= (int16_t) mode_info.XResolution) game_cursor_x = (int16_t) mode_info.XResolution - 1;
  if (game_cursor_y >= (int16_t) mode_info.YResolution) game_cursor_y = (int16_t) mode_info.YResolution - 1;

  /* Pause menu interaction */
  if (*state == STATE_PAUSE) {
    uint16_t sw = mode_info.XResolution;
    uint16_t sh = mode_info.YResolution;

    uint16_t box_w = sw / 3;
    uint16_t box_h = sh / 6;
    uint16_t box_x = (sw - box_w) / 2;
    uint16_t box_y = (sh - box_h) / 2;
    uint16_t btn_h = box_h / 2;
    uint16_t btn_w = box_w - (sw / 40);
    uint16_t btn_x = box_x + (sw / 80);

    for (int b = 0; b < 2; b++) {
      uint16_t btn_y = box_y + b * (btn_h) + (box_h - 2 * btn_h) / 2;
      if (game_cursor_x >= btn_x && game_cursor_x <= btn_x + btn_w &&
          game_cursor_y >= btn_y && game_cursor_y <= btn_y + btn_h) {
        pause_sel = b;
        if (pkt->lb) {
          if (pause_sel == 0) {
            *state = STATE_GAME;
          } else {
            *state = STATE_MENU;
          }
        }
        break;
      }
    }
    return;
  }

  /* Game over menu interaction */
  if (*state == STATE_GAMEOVER || game_over) {
    uint16_t sw = mode_info.XResolution;
    uint16_t sh = mode_info.YResolution;

    uint16_t btn_h = sh / 12;
    uint16_t btn_w = sw / 3;
    uint16_t btn_x = (sw - btn_w) / 2;
    uint16_t start_y = sh * 2 / 3;

    for (int b = 0; b < GAMEOVER_BTN_COUNT; b++) {
      uint16_t btn_y = start_y + b * (btn_h + sh / 30);
      if (game_cursor_x >= btn_x && game_cursor_x <= btn_x + btn_w &&
          game_cursor_y >= btn_y && game_cursor_y <= btn_y + btn_h) {
        gameover_sel = b;
        if (pkt->lb) {
          if (gameover_sel == 0) {
            /* Restart */
            game_over = false;
            game_init();
            *state = STATE_GAME;
          } else {
            *state = STATE_MENU;
          }
        }
        break;
      }
    }
    return;
  }
}

void game_destroy(void) {
  player_destroy();
  world_destroy();

  /* Keep shared assets loaded for faster restart; they will be freed
     by game_unload_assets() at program exit. */
  game_over = false;
}

void game_load_assets(void) {
  if (hay_sprite != NULL && run_anim_forward != NULL && jump_anim_forward != NULL && run_anim_backwards != NULL && jump_anim_backwards != NULL) return;

  xpm_map_t run_forward_frames[2] = {
    (xpm_map_t) player1_1_forward,
    (xpm_map_t) player1_2_forward
  };

  xpm_map_t run_backwards_frames[2] = {
    (xpm_map_t) player1_1_backwards,
    (xpm_map_t) player1_2_backwards
  };

  xpm_map_t jump_forward_frames[1] = {
    (xpm_map_t) player1_1_forward
  };

  xpm_map_t jump_backwards_frames[1] = {
    (xpm_map_t) player1_1_backwards
  };

  hay_sprite = sprite_create((xpm_map_t) obstacle1);
  run_anim_forward     = asprite_create(run_forward_frames, 2, 8);
  run_anim_backwards   = asprite_create(run_backwards_frames, 2, 8);
  jump_anim_forward    = asprite_create(jump_forward_frames, 1, 1);
  jump_anim_backwards  = asprite_create(jump_backwards_frames, 1, 1);
}

void game_unload_assets(void) {
  if (run_anim_forward)  { asprite_destroy(run_anim_forward); run_anim_forward = NULL; }
  if (jump_anim_forward) { asprite_destroy(jump_anim_forward); jump_anim_forward = NULL; }
  if (run_anim_backwards)  { asprite_destroy(run_anim_backwards); run_anim_backwards = NULL; }
  if (jump_anim_backwards) { asprite_destroy(jump_anim_backwards); jump_anim_backwards = NULL; }
  if (hay_sprite) { sprite_destroy(hay_sprite); hay_sprite = NULL; }
}
