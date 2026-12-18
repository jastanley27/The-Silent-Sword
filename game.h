#ifndef GAME_H
#define GAME_H

#include <snes.h>

/* Screen & world geometry */
#define SCREEN_WIDTH      256
#define LEVEL_WIDTH       1024
#define CAMERA_MAX        (LEVEL_WIDTH - SCREEN_WIDTH)
#define GROUND_Y          160

/* Entities & combat tuning */
#define ENEMY_COUNT       8
#define BOSS_INDEX        7
#define PLAYER_SPEED      2
#define JUMP_SPEED        (-9)
#define JUMP_CUT          (-3)
#define COYOTE_FRAMES     6
#define JUMP_BUF_FRAMES   6
#define ATK_BUF_FRAMES    6
#define ATTACK_FRAMES     18
#define ATTACK_ACTIVE_HI  12
#define ATTACK_ACTIVE_LO  6
#define INVULN_FRAMES     44
#define HURT_FRAMES       14
#define HIT_STUN          16
#define PLAYER_DAMAGE     15
#define PARRY_WINDOW      9
#define PARRY_STUN        52
#define KILL_HEAL         8
#define PLUNGE_DAMAGE     22
#define WAVE_DAMAGE       14
#define WAVE_COST         30
#define WAVE_SPEED        4
#define WAVE_RANGE        164
#define CHASE_RANGE       148
#define BOSS_ARENA_X      640

/* 8x32x32 sheet indices */
#define PLAYER_FRAME_IDLE   0
#define PLAYER_FRAME_WALK1  1
#define PLAYER_FRAME_WALK2  2
#define PLAYER_FRAME_WIND   3
#define PLAYER_FRAME_STRIKE 4
#define PLAYER_FRAME_FX     5
#define PLAYER_FRAME_JUMP   6
#define PLAYER_FRAME_GUARD  7

typedef enum {
    STATE_TITLE = 0,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAMEOVER,
    STATE_LEVEL_CLEAR
} GameState;

typedef enum {
    ENEMY_SOLDIER = 0,  /* Bell-Thrall: telegraphed halberd thrust */
    ENEMY_WRAITH,       /* Lantern Wisp: hovers & swoops */
    ENEMY_HOUND,        /* Stone Hound: low pounce */
    ENEMY_BOSS          /* Archon Vael / Hollow Cantor */
} EnemyType;

typedef enum {
    ES_IDLE = 0,
    ES_CHASE,
    ES_WINDUP,
    ES_ATTACK,
    ES_RECOVER,
    ES_STUN
} EnemyState;

typedef struct {
    s16 x, y;
    s16 vx, vy;
    u8 hp;
    u8 max_hp;
    u8 facing;
    u8 on_ground;
    u8 coyote_timer;
    u8 jump_buf;
    u8 atk_buf;
    u8 attacking;
    u8 attack_timer;
    u8 blocking;
    u8 guard_timer;
    u8 invuln_timer;
    u8 hurt_timer;
    u8 dash_timer;
    u8 dash_cd;
    u8 plunge;
    u8 ember;
    u8 cast_timer;
    s8 knock;
    u8 swing_hits;
    u8 anim_frame;
    u8 anim_timer;
    u8 combo_step;
} Player;

typedef struct {
    s16 x, y;
    s16 base_y;
    s16 vx;
    s16 dash;
    u8 type;
    u8 hp;
    u8 max_hp;
    u8 active;
    u8 state;
    u8 timer;
    u8 hit_timer;
    u8 dealt;
    u8 facing;
    s8 knock;
    u8 enraged;
} Enemy;

extern GameState current_state;
extern Player player;
extern Enemy enemies[ENEMY_COUNT];
extern s16 camera_x;

#endif