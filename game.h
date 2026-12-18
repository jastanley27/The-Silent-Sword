#ifndef GAME_H
#define GAME_H

#include <snes.h>

/* Level / screen */
#define SCREEN_WIDTH   256
#define LEVEL_WIDTH    1024
#define CAMERA_MAX     (LEVEL_WIDTH - SCREEN_WIDTH)
#define GROUND_Y       160   /* sprite top; 32px tall sprite stands on y=192 */

/* Gameplay tuning */
#define ENEMY_COUNT    8
#define BOSS_INDEX     7
#define PLAYER_SPEED   2
#define JUMP_SPEED     (-9)
#define JUMP_CUT       (-3)
#define ATTACK_FRAMES  18    /* 18..13 wind-up, 12..6 active, 5..1 recovery */
#define ATTACK_ACTIVE_HI 12
#define ATTACK_ACTIVE_LO 6
#define INVULN_FRAMES  45
#define HURT_FRAMES    14
#define HIT_STUN       16
#define PLAYER_DAMAGE  15
#define PARRY_WINDOW   8     /* frames after pressing guard that count as a parry */
#define PARRY_STUN     50
#define KILL_HEAL      8
#define PLUNGE_DAMAGE  20    /* Y while airborne: dive strike */
#define WAVE_DAMAGE    12    /* X: sword wave */
#define WAVE_COST      30    /* ember cost of a wave */
#define WAVE_SPEED     4
#define WAVE_RANGE     150   /* pixels travelled before it fades */
#define CHASE_RANGE    140
#define BOSS_ARENA_X   640

/* Player sprite sheet: 8 frames of 32x32 in two rows (see tools_art.py) */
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
    ENEMY_SOLDIER = 0,  /* Hollow Soldier: spear thrust after a telegraph  */
    ENEMY_WRAITH,       /* Ashen Wraith:   hovers, then swoops             */
    ENEMY_HOUND,        /* Iron Hound:     pounces in a straight line      */
    ENEMY_BOSS          /* Gatekeeper:     slam + charge, enrages at half  */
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
    u8 facing;       /* 0 = right, 1 = left */
    u8 on_ground;
    u8 attacking;
    u8 attack_timer;
    u8 blocking;
    u8 guard_timer;  /* frames since guard was pressed (parry window) */
    u8 invuln_timer;
    u8 hurt_timer;   /* input lock while recoiling */
    u8 dash_timer;   /* >0 while dashing (invulnerable) */
    u8 dash_cd;      /* frames until the next dash is allowed */
    u8 plunge;       /* 1 while diving (airborne Y attack) */
    u8 ember;        /* 0..100, fuels the sword wave */
    u8 cast_timer;   /* wave casting pose */
    s8 knock;        /* horizontal recoil, decays to 0 */
    u8 swing_hits;   /* bitmask of enemies already hit by this swing */
    u8 anim_frame;
    u8 anim_timer;
} Player;

typedef struct {
    s16 x, y;
    s16 base_y;      /* resting height (wraith hovers) */
    s16 vx;          /* movement speed in pixels/frame */
    s16 dash;        /* signed dash velocity while attacking */
    u8 type;         /* EnemyType */
    u8 hp;
    u8 max_hp;
    u8 active;
    u8 state;        /* EnemyState */
    u8 timer;
    u8 hit_timer;    /* >0 = white hit flash */
    u8 dealt;        /* this attack already connected */
    u8 facing;       /* 0 = right, 1 = left */
    s8 knock;
} Enemy;

extern GameState current_state;
extern Player player;
extern Enemy enemies[ENEMY_COUNT];
extern s16 camera_x;

#endif
