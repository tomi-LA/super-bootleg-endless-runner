#include "world.h"
#include "player.h"
#include "graphics.h"
#include <stdlib.h>

#include "../../assets/sprites/background.xpm"

static uint8_t     difficulty     = 0;  /* 0=Easy  1=Normal  2=Hard */

static obstacle_t  obstacles[WORLD_MAX_OBSTACLES];
static sprite_t   *hay_tile      = NULL;
static uint16_t    tile_size     = 0;
static uint16_t    ground_y      = 0;
static uint16_t    screen_w      = 0;
static uint16_t    screen_h      = 0;
static uint16_t    next_spawn_px = 0; /* distance until next obstacle group */
static uint32_t    ticks         = 0; /* total ticks since game start */

/* Scrolling background */
static uint8_t    *bg_raw        = NULL;
static uint16_t    bg_raw_w      = 0;
static uint16_t    bg_raw_h      = 0;
static uint32_t    bg_offset     = 0; /* horizontal scroll offset in screen pixels */

/* Pre-baked draw data (built once) so the per-frame background draw avoids
   per-pixel multiply/divide/modulo and function-call overhead. Output is
   pixel-identical to the naive loop.
   - bg_vscaled: background vertically scaled to screen height, still at the
     source horizontal resolution (screen_h rows x bg_raw_w cols, native fmt).
   - col_src:    for each screen column, its base source column. */
static uint8_t    *bg_vscaled    = NULL;
static uint16_t   *col_src        = NULL;

void world_set_difficulty(uint8_t d) {
  difficulty = (d > 2) ? 2 : d;
}

uint8_t world_get_difficulty(void) {
  return difficulty;
}

/* Returns scroll speed for a given score, offset by difficulty */
uint8_t world_get_speed(void) {
  uint32_t score = player_get()->score;
  uint8_t base;
  if      (score >= LEVEL_5_SCORE) base = LEVEL_5_SPEED;
  else if (score >= LEVEL_4_SCORE) base = LEVEL_4_SPEED;
  else if (score >= LEVEL_3_SCORE) base = LEVEL_3_SPEED;
  else if (score >= LEVEL_2_SCORE) base = LEVEL_2_SPEED;
  else                             base = LEVEL_1_SPEED;
  return base + difficulty + 1;
}

/* Returns current level (1-5) */
uint8_t world_get_level(void) {
  uint32_t score = player_get()->score;
  if (score >= LEVEL_5_SCORE) return 5;
  if (score >= LEVEL_4_SCORE) return 4;
  if (score >= LEVEL_3_SCORE) return 3;
  if (score >= LEVEL_2_SCORE) return 2;
  return 1;
}

/* Returns max stack height for current level */
static uint8_t get_max_stack(void) {
  switch (world_get_level()) {
    case 5: return LEVEL_5_MAX_STACK;
    case 4: return LEVEL_4_MAX_STACK;
    case 3: return LEVEL_3_MAX_STACK;
    case 2: return LEVEL_2_MAX_STACK;
    default: return LEVEL_1_MAX_STACK;
  }
}

/* Returns a random stack height biased by level */
static uint8_t random_stack(void) {
  uint8_t max = get_max_stack();
  if (max == 1) return 1;

  uint8_t level = world_get_level();
  int roll = rand() % 10;

  if (level == 2) return (roll < 6) ? 1 : 2;
  if (level == 3) return (roll < 3) ? 1 : (roll < 7) ? 2 : 3;
  if (level == 4) return (roll < 2) ? 1 : (roll < 4) ? 2 : (roll < 7) ? 3 : 4;
  /* level 5 */
  return (roll < 1) ? 1 : (roll < 3) ? 2 : (roll < 5) ? 3 : (roll < 8) ? 4 : 5;
}

static uint16_t next_spawn_gap(void) {
  uint16_t gap_min = screen_w / OBSTACLE_GAP_MIN_RATIO;
  uint16_t gap_max = screen_w / OBSTACLE_GAP_MAX_RATIO;

  if (gap_max <= gap_min) {
    return gap_min;
  }
  return gap_min + rand() % (gap_max - gap_min);
}

/* Spawns a staircase: num_cols columns, each one tile taller (stack 1, 2, 3...) */
static void spawn_staircase(uint8_t num_cols) {
  int slots[5];
  uint8_t found = 0;
  for (int i = 0; i < WORLD_MAX_OBSTACLES && found < num_cols; i++) {
    if (!obstacles[i].active) slots[found++] = i;
  }
  if (found < num_cols) return;

  for (uint8_t c = 0; c < num_cols; c++) {
    uint8_t stack              = c + 1;
    obstacles[slots[c]].x     = (int16_t)(screen_w + c * tile_size);
    obstacles[slots[c]].y     = ground_y - stack * tile_size;
    obstacles[slots[c]].stack = stack;
    obstacles[slots[c]].active = true;
  }
  next_spawn_px = next_spawn_gap();
}

/* Spawns a new obstacle at the right edge of the screen */
static void spawn_obstacle(void) {
  uint8_t stack = random_stack();
  if (stack > 1) {
    spawn_staircase(stack);
    return;
  }
  for (int i = 0; i < WORLD_MAX_OBSTACLES; i++) {
    if (!obstacles[i].active) {
      obstacles[i].x      = screen_w;
      obstacles[i].y      = ground_y - tile_size;
      obstacles[i].stack  = 1;
      obstacles[i].active = true;
      next_spawn_px       = next_spawn_gap();
      return;
    }
  }
}

static void world_free_bg_cache(void) {
  if (bg_vscaled != NULL) { free(bg_vscaled); bg_vscaled = NULL; }
  if (col_src    != NULL) { free(col_src);    col_src    = NULL; }
}

/* Build bg_vscaled and col_src from bg_raw. Runs once per background load. */
static void world_build_bg_cache(void) {
  world_free_bg_cache();
  if (bg_raw == NULL || bg_raw_w == 0 || bg_raw_h == 0 ||
      screen_w == 0 || screen_h == 0) {
    return;
  }

  unsigned bpp = vg_bytes_per_pixel();

  bg_vscaled = (uint8_t *) malloc((size_t) screen_h * bg_raw_w * bpp);
  col_src    = (uint16_t *) malloc((size_t) screen_w * sizeof(uint16_t));
  if (bg_vscaled == NULL || col_src == NULL) {
    world_free_bg_cache();
    return;
  }

  for (uint16_t sy = 0; sy < screen_h; sy++) {
    uint16_t src_y = (uint16_t)((size_t) sy * bg_raw_h / screen_h);
    for (uint16_t x = 0; x < bg_raw_w; x++) {
      size_t   sidx = ((size_t) src_y * bg_raw_w + x) * 4;
      size_t   o    = ((size_t) sy * bg_raw_w + x) * bpp;
      bg_vscaled[o] = bg_raw[sidx + 0];                       /* B */
      if (bpp >= 2) bg_vscaled[o + 1] = bg_raw[sidx + 1];     /* G */
      if (bpp >= 3) bg_vscaled[o + 2] = bg_raw[sidx + 2];     /* R */
      if (bpp == 4) bg_vscaled[o + 3] = 0;
    }
  }

  for (uint16_t sx = 0; sx < screen_w; sx++) {
    col_src[sx] = (uint16_t)((size_t) sx * bg_raw_w / screen_w);
  }
}

static void world_load_background(void) {
  if (bg_raw != NULL) {
    free(bg_raw);
    bg_raw = NULL;
  }
  world_free_bg_cache();

  xpm_image_t bg_img;
  bg_raw = xpm_load((xpm_map_t) background, XPM_8_8_8_8, &bg_img);
  if (bg_raw == NULL) {
    bg_raw_w = 0;
    bg_raw_h = 0;
    return;
  }

  bg_raw_w = bg_img.width;
  bg_raw_h = bg_img.height;
  bg_offset = 0;

  world_build_bg_cache();
}

void world_init(sprite_t *hay_sprite) {
  screen_w  = mode_info.XResolution;
  screen_h  = mode_info.YResolution;
  ground_y  = GROUND_Y(screen_h);
  tile_size = screen_h / OBSTACLE_TILE_SIZE_RATIO;
  hay_tile  = hay_sprite;
  ticks     = 0;
  world_load_background();

  for (int i = 0; i < WORLD_MAX_OBSTACLES; i++) {
    obstacles[i].active = false;
  }

  next_spawn_px = 0;


}

static void world_draw_background(void) {
  if (bg_raw == NULL || bg_raw_w == 0 || bg_raw_h == 0 ||
      bg_vscaled == NULL || col_src == NULL) {
    vg_draw_rectangle(0, 0, screen_w, ground_y, 0x4CC9F0);
    vg_draw_rectangle(0, ground_y, screen_w, screen_h - ground_y, 0x2F7D32);
    return;
  }

  uint8_t *bb    = vg_back_buffer();
  unsigned bpp   = vg_bytes_per_pixel();
  uint16_t off   = (uint16_t) bg_offset;          /* always < screen_w */
  size_t   srow_stride = (size_t) bg_raw_w * bpp;
  size_t   drow_stride = (size_t) screen_w * bpp;

  for (uint16_t sy = 0; sy < screen_h; sy++) {
    const uint8_t *srow = bg_vscaled + (size_t) sy * srow_stride;
    uint8_t       *drow = bb         + (size_t) sy * drow_stride;

    for (uint16_t sx = 0; sx < screen_w; sx++) {
      /* col_src[sx] and off are both < bg_raw_w, so one subtract replaces % */
      uint16_t wrapped_sx = sx + off;
      if (wrapped_sx >= screen_w) {
        wrapped_sx -= screen_w;
      }

      uint16_t src_x = col_src[wrapped_sx];

      const uint8_t *sp = srow + (size_t) src_x * bpp;
      uint8_t       *dp = drow + (size_t) sx * bpp;

      dp[0] = sp[0];
      if (bpp >= 2) dp[1] = sp[1];
      if (bpp >= 3) dp[2] = sp[2];
      if (bpp == 4) dp[3] = sp[3];
    }
  }
}

void world_update(app_state_t *state) {
  ticks++;
  uint8_t   speed  = world_get_speed();
  player_t *player = player_get();

  /* Scroll background in screen pixels */
  if (screen_w > 0) {
    bg_offset = (bg_offset + speed) % screen_w;
  }

  /* Scroll all obstacles left */
  for (int i = 0; i < WORLD_MAX_OBSTACLES; i++) {
    if (!obstacles[i].active) {
      continue;
    }
    obstacles[i].x -= speed;

    /* Despawn when off screen */
    if (obstacles[i].x + (int16_t) tile_size < 0) {
      obstacles[i].active = false;
      continue;
    }

    /* Collision detection with player */
    uint16_t player_w = player_get_width();
    uint16_t player_h = player_get_height();

    bool x_overlap = (int16_t)(player->x + player_w) > obstacles[i].x &&
                     player->x < obstacles[i].x + (int16_t)tile_size;

    if (!x_overlap) continue;

    /* Land on top: falling fast enough, player top above block top, bottom reaches it,
       and no taller block is also in x_overlap (always land on the highest one) */
    if (!player->on_ground && player->vel_y >= PLAYER_MIN_LAND_VEL &&
        player->y < obstacles[i].y &&
        player->y + (int16_t)player_h >= obstacles[i].y &&
        obstacles[i].y >= player->takeoff_y - (int16_t)tile_size) {
      player_land(obstacles[i].y - (int16_t)player_h);
      continue;
    }

    /* Side collision: push the player out through whichever face has the
       smaller penetration depth — that face is the one they entered from.
       This handles both the obstacle scrolling into the player from the right
       and the player walking left into the obstacle's right face. */
    bool y_overlap = player->y + (int16_t)player_h > obstacles[i].y &&
                     player->y < (int16_t)ground_y;
    if (y_overlap && (player->on_ground || player->vel_y >= 0)) {
      int16_t pen_left  = (int16_t)(player->x + player_w) - obstacles[i].x;
      int16_t pen_right = obstacles[i].x + (int16_t)tile_size - player->x;

      if (pen_left <= pen_right) {
        /* Approached from the left — push left */
        player->x = obstacles[i].x - (int16_t)player_w;
        if (player->vel_x > 0) player->vel_x = 0;
      } else {
        /* Approached from the right — push right */
        player->x = obstacles[i].x + (int16_t)tile_size;
        if (player->vel_x < 0) player->vel_x = 0;
      }
    }
  }

  /* If player is elevated and no longer above a block, start falling */
  if (player->on_ground && player->y + (int16_t)player_get_height() < (int16_t)ground_y) {
    bool supported = false;
    for (int i = 0; i < WORLD_MAX_OBSTACLES; i++) {
      if (!obstacles[i].active) continue;
      uint16_t pw = player_get_width();
      uint16_t ph = player_get_height();
      bool ox = (int16_t)(player->x + pw) >= obstacles[i].x &&
                player->x <= obstacles[i].x + (int16_t)tile_size;
      if (ox && player->y + (int16_t)ph == obstacles[i].y) {
        supported = true;
        break;
      }
    }
    if (!supported) player->on_ground = false;
  }

  /* Ground collision */
  if (!player->on_ground && player->y + (int16_t)player_get_height() > (int16_t)ground_y) {
    player_land(ground_y - (int16_t)player_get_height());
  }

  /* Spawn new obstacles */
  if (next_spawn_px <= speed) {
    spawn_obstacle();
  } else {
    next_spawn_px -= speed;
  }
}

void world_draw(void) {
  world_draw_background();

  /* Draw ground line */
  vg_draw_hline(0, ground_y, screen_w, 0x7AB648);

  /* Draw obstacles */
  for (int i = 0; i < WORLD_MAX_OBSTACLES; i++) {
    if (!obstacles[i].active) {
      continue;
    }
    /* Only draw if at least partially on screen */
    if (obstacles[i].x >= (int16_t) screen_w || obstacles[i].x + (int16_t) tile_size <= 0) {
      continue;
    }
    for (uint8_t s = 0; s < obstacles[i].stack; s++) {
      uint16_t tile_y = ground_y - (s + 1) * tile_size;
      if (hay_tile != NULL) {
        /* Pass the real x (possibly negative) — sprite_draw_scaled clips correctly */
        sprite_draw_scaled(hay_tile, obstacles[i].x, (int16_t) tile_y,
                           tile_size / hay_tile->width + 1);
      } else {
        uint16_t draw_x = (obstacles[i].x < 0) ? 0 : (uint16_t) obstacles[i].x;
        uint16_t w = (obstacles[i].x < 0)
                     ? (uint16_t)(tile_size + obstacles[i].x)
                     : tile_size;
        vg_draw_rectangle(draw_x, tile_y, w, tile_size, 0x9F5A52);
      }
    }
  }
}

void world_destroy(void) {
  /* hay_tile owned by game.c */
  hay_tile = NULL;
  for (int i = 0; i < WORLD_MAX_OBSTACLES; i++) {
    obstacles[i].active = false;
  }

  if (bg_raw != NULL) {
    free(bg_raw);
    bg_raw   = NULL;
    bg_raw_w = 0;
    bg_raw_h = 0;
  }
  world_free_bg_cache();
  bg_offset = 0;
}
