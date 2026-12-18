#ifndef GAME_H
#define GAME_H

#include <snes.h>

/* Game palette, SNES BGR555. RGB5 takes r,g,b as 0-31 (hex >> 3). */
#define COL_RED     RGB5(27, 8, 4)    /* #dd4027 */
#define COL_ORANGE  RGB5(30, 20, 10)  /* #f3a257 */
#define COL_BLUE    RGB5(3, 8, 16)    /* #1c4286 */

/* Level / screen */
#define SCREEN_WIDTH   256
#define LEVEL_WIDTH    1024
#define CAMERA_MAX     (LEVEL_WIDTH - SCREEN_WIDTH)
#define GROUND_Y       160   /* sprite top; 32px tall sprite stands on y=192 */

/* Gameplay tuning */
#define ENEMY_COUNT    8
#define PLAYER_SPEED   2
#define JUMP_SPEED     (-7)
#define ATTACK_FRAMES  14
#define INVULN_FRAMES  45
#define HIT_STUN       16
#define PLAYER_DAMAGE  15
#define CHASE_RANGE    140

/* Player sprite frames (32x32 = 4 tiles per frame) */
#define PLAYER_FRAME_IDLE   0
#define PLAYER_FRAME_WALK1  1
#define PLAYER_FRAME_WALK2  2
#define PLAYER_FRAME_SLASH  3

typedef enum {
    STATE_TITLE = 0,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAMEOVER,
    STATE_LEVEL_CLEAR
} GameState;

typedef enum {
    ENEMY_SOLDIER = 0,  /* Hollow Soldier */
    ENEMY_WRAITH,       /* Ashen Wraith   */
    ENEMY_HOUND,        /* Iron Hound     */
    ENEMY_BOSS          /* Gatekeeper     */
} EnemyType;

typedef struct {
    s16 x, y;
    s16 vx, vy;
    u8 hp;
    u8 max_hp;
    u8 facing;       /* 0 = right, 1 = left */
    u8 on_ground;
    u8 attacking;
    u8 attack_timer;
    u8 blocking;
    u8 invuln_timer;
    u8 anim_frame;
    u8 anim_timer;
} Player;

typedef struct {
    s16 x, y;
    s16 vx;          /* chase speed in pixels/frame */
    u8 type;         /* EnemyType */
    u8 hp;
    u8 active;
    u8 hit_timer;
    u8 facing;       /* 0 = right, 1 = left */
} Enemy;

extern GameState current_state;
extern Player player;
extern Enemy enemies[ENEMY_COUNT];
extern s16 camera_x;
extern u8 bgm_volume;

#endif