#ifndef _WORLD_H_
#define _WORLD_H_

#include <lcom/lcf.h>
#include <stdint.h>
#include <stdbool.h>

#include "app_state.h"
#include "sprite.h"

/* Maximum number of obstacles on screen at once */
#define WORLD_MAX_OBSTACLES 12

/* Obstacle tile size — hay bale is a square tile */
#define OBSTACLE_TILE_SIZE_RATIO 13  /* tile = screen_height / 13 */

/* Minimum and maximum gap between obstacle groups */
#define OBSTACLE_GAP_MIN_RATIO 4   /* min_gap = screen_width / 4 */
#define OBSTACLE_GAP_MAX_RATIO 2   /* max_gap = screen_width / 2 */

/* Max stack height per level */
#define LEVEL_1_MAX_STACK  1
#define LEVEL_2_MAX_STACK  2
#define LEVEL_3_MAX_STACK  3
#define LEVEL_4_MAX_STACK  4
#define LEVEL_5_MAX_STACK  5

typedef struct {
  int16_t  x;
  int16_t  y;
  uint8_t  stack;   /* how many tiles tall */
  bool     active;
} obstacle_t;

void world_init(sprite_t *hay_sprite);
void world_update(app_state_t *state);
void world_draw(void);
void world_destroy(void);

/* Returns current scroll speed based on score + difficulty */
uint8_t world_get_speed(void);

/* Returns current level (1-5) */
uint8_t world_get_level(void);

/* Difficulty: 0=Easy  1=Normal  2=Hard */
void    world_set_difficulty(uint8_t d);
uint8_t world_get_difficulty(void);

#endif
