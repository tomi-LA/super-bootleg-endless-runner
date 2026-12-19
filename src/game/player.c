#include "player.h"
#include "graphics.h"
#include "world.h"

static player_t    player;
static asprite_t  *anim_run_forward    = NULL;
static asprite_t  *anim_run_backwards  = NULL;
static asprite_t  *anim_jump_forward   = NULL;
static asprite_t  *anim_jump_backwards = NULL;
static uint16_t    sprite_w   = 24;
static uint16_t    sprite_h   = 24;

void player_init(asprite_t *run_forward_anim, asprite_t *jump_forward_anim, asprite_t *run_backwards_anim, asprite_t *jump_backwards_anim) {
  uint16_t sw = mode_info.XResolution;
  uint16_t sh = mode_info.YResolution;

  if (run_forward_anim != NULL && run_forward_anim->num_frames > 0 && run_forward_anim->frames[0] != NULL) {
    sprite_w = run_forward_anim->frames[0]->width  * PLAYER_SCALE;
    sprite_h = run_forward_anim->frames[0]->height * PLAYER_SCALE;
  } else {
    sprite_w = 24 * PLAYER_SCALE;
    sprite_h = 24 * PLAYER_SCALE;
  }

  player.score       = 0;
  player.x           = sw / PLAYER_SCREEN_X_RATIO;
  player.y           = GROUND_Y(sh) - sprite_h;
  player.vel_y       = 0;
  player.vel_x       = -(int16_t) world_get_speed();
  player.on_ground   = true;
  player.takeoff_y   = GROUND_Y(sh);
  player.jumps_left  = PLAYER_MAX_JUMPS;
  player.facing_right = true;
  player.fast_falling = false;
  player.dead        = false;

  anim_run_forward = run_forward_anim;
  anim_run_backwards = run_backwards_anim;
  anim_jump_forward = jump_forward_anim;
  anim_jump_backwards = jump_backwards_anim;

  if (anim_run_forward)  asprite_reset(anim_run_forward);
  if (anim_jump_forward) asprite_reset(anim_jump_forward);
  if (anim_run_backwards) asprite_reset(anim_run_backwards);
  if (anim_jump_backwards) asprite_reset(anim_jump_backwards);
}

void player_update(app_state_t *state) {
  if (player.dead) {
    *state = STATE_GAMEOVER;
    return;
  }

  /* Apply gravity */
  if (!player.on_ground) {
    player.vel_y += PLAYER_GRAVITY;
    player.y     += player.vel_y;
  }

  /* Update horizontal position relative to world scroll */
  player.x += player.vel_x;

  /* Clamp to screen bounds */
  if (player.x < 0) {
    player.dead = true;
  }
  if (player.x + (int16_t) sprite_w >= (int16_t) mode_info.XResolution) {
    player.x     = (int16_t) mode_info.XResolution - (int16_t) sprite_w;
    player.vel_x = 0;
  }

  /* Increase score over time */
  player.score++;
}

void player_draw(void) {
  if (player.dead) {
    return;
  }

  asprite_t *current_anim;
  if (player.facing_right) {
    current_anim = player.on_ground ? anim_run_forward : anim_jump_forward;
  } else {
    current_anim = player.on_ground ? anim_run_backwards : anim_jump_backwards;
  }
  if (current_anim == NULL) {
    /* Fallback: draw a green rectangle so the player is always visible */
    vg_draw_rectangle((uint16_t) player.x, (uint16_t) player.y,
                      sprite_w, sprite_h, 0x5AD28C);
    return;
  }

  if (player.on_ground) {
    asprite_tick_scaled(current_anim, (uint16_t) player.x, (uint16_t) player.y, PLAYER_SCALE);
  } else {
    asprite_draw_scaled(current_anim, (uint16_t) player.x, (uint16_t) player.y, PLAYER_SCALE);
  }
}

void player_destroy(void) {
  /* Sprites are owned by game.c — don't free here */
  anim_run_forward    = NULL;
  anim_run_backwards  = NULL;
  anim_jump_forward   = NULL;
  anim_jump_backwards = NULL;
}

void player_jump(void) {
  if (player.jumps_left == 0) {
    return;
  }
  player.takeoff_y    = player.y + (int16_t)sprite_h;
  player.vel_y        = PLAYER_JUMP_VEL;
  player.on_ground    = false;
  player.fast_falling = false;
  player.jumps_left--;
}

void player_move_left(void) {
  player.vel_x    = -(int16_t)(world_get_speed() + PLAYER_MOVE_SPEED);
  player.facing_right = false;
}

void player_move_right(void) {
  player.vel_x    = PLAYER_MOVE_SPEED;
  player.facing_right = true;
}

void player_fast_fall(void) {
  if (player.on_ground) {
    return;
  }
  player.vel_y      = PLAYER_FAST_FALL_VEL;
  player.fast_falling = true;
}

void player_stop_x(void) {
  player.vel_x = -(int16_t) world_get_speed();
}

void player_kill(void) {
  player.dead = true;
}

void player_land(int16_t ground_y) {
  player.y          = ground_y;
  player.vel_y      = 0;
  player.on_ground  = true;
  player.jumps_left = PLAYER_MAX_JUMPS;
  player.fast_falling = false;
}

player_t *player_get(void) {
  return &player;
}

uint16_t player_get_width(void) {
  return sprite_w;
}

uint16_t player_get_height(void) {
  return sprite_h;
}
