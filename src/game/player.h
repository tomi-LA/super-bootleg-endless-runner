#ifndef _PLAYER_H_
#define _PLAYER_H_

#include <lcom/lcf.h>
#include <stdint.h>
#include <stdbool.h>

#include "app_state.h"
#include "sprite.h"

/* Physics constants */
#define PLAYER_JUMP_VEL      -15  /* initial vertical velocity on jump */
#define PLAYER_FAST_FALL_VEL  8   /* vertical velocity when fast falling */
#define PLAYER_GRAVITY        1   /* gravity applied per tick */
#define PLAYER_MOVE_SPEED     4   /* horizontal speed (world scrolls at 2..4 by level) */
#define PLAYER_MAX_JUMPS      1   /* max jumps before landing */
#define PLAYER_MIN_LAND_VEL   4   /* min downward velocity to land on a block */
#define PLAYER_SCALE          4   /* sprite scale factor */

/* Player horizontal position on screen — fixed, world scrolls around it */
#define PLAYER_SCREEN_X_RATIO 4   /* x = screen_width / 4 */

typedef struct {
  int16_t  x;           /* screen x position (mostly fixed) */
  int16_t  y;           /* screen y position */
  int16_t  vel_y;       /* vertical velocity */
  int16_t  vel_x;       /* horizontal velocity relative to world */
  bool     on_ground;
  int16_t  takeoff_y;   /* player bottom y at jump moment */
  uint8_t  jumps_left;  /* remaining jumps (max 2) */
  bool     facing_right;
  bool     fast_falling;
  uint32_t score;       /* distance score */
  bool     dead;
} player_t;

void      player_init(asprite_t *run_forward_anim, asprite_t *jump_forward_anim, asprite_t *run_backwards_anim, asprite_t *jump_backwards_anim);
void      player_update(app_state_t *state);
void      player_draw(void);
void      player_destroy(void);

void      player_jump(void);
void      player_move_left(void);
void      player_move_right(void);
void      player_fast_fall(void);
void      player_stop_x(void);

player_t *player_get(void);
uint16_t  player_get_width(void);
uint16_t  player_get_height(void);

/* Called by world when player hits an obstacle */
void      player_kill(void);

/* Called by world when player lands on ground */
void      player_land(int16_t ground_y);

#endif
