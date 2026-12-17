#ifndef GAME_H
#define GAME_H

#include <snes.h>

// Primary #179 color foundation in SNES 15-bit BGR555
#define COL_BLACK        RGB15(2, 2, 2)    // #111111
#define COL_SILVER_MUTE  RGB15(14, 14, 14) // #777777
#define COL_SILVER_PALE  RGB15(19, 19, 19) // #999999
#define COL_CRIMSON      RGB15(17, 2, 4)   // Blood / Ember accent

typedef enum {
    STATE_TITLE = 0,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAMEOVER,
    STATE_LEVEL_CLEAR
} GameState;

typedef struct {
    s16 x, y;
    s16 vx, vy;
    u8 hp;
    u8 max_hp;
    u8 facing;       // 0 = right, 1 = left
    u8 on_ground;
    u8 attacking;
    u8 attack_timer;
    u8 blocking;
    u8 invuln_timer;
    u8 anim_frame;
} Player;

typedef struct {
    s16 x, y;
    s16 vx;
    u8 type;         // 0=Hollow Soldier, 1=Ashen Wraith, 2=Iron Hound, 3=Gatekeeper Boss
    u8 hp;
    u8 active;
    u8 hit_timer;
} Enemy;

extern GameState current_state;
extern Player player;
extern Enemy enemies[8];
extern s16 camera_x;
extern u8 bgm_volume;

void init_game(void);
void update_player(u16 pad);
void update_enemies(void);
void check_combat_collisions(void);

#endif
