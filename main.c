/*
 * THE SILENT SWORD - Level 1: THE FORGOTTEN PASS
 * Parallax sky (BG2) + ruined foreground (BG1) + BG3 text HUD.
 * Combat: telegraphed enemy attacks, guard + parry, hit-stop, shake.
 * Palette: WS Color Trio #179 (see tools_art.py).
 */
#include <snes.h>
#include "game.h"

#ifndef BG3_MODE1_PRIORITY_HIGH
#define BG3_MODE1_PRIORITY_HIGH 0x08
#endif

/* Graphics + audio exported from data.asm */
extern char master_pal, master_pal_end;
extern char flash_pal, flash_pal_end;
extern char forgotten_pass_pic, forgotten_pass_pic_end;
extern char forgotten_pass_map, forgotten_pass_map_end;
extern char forgotten_sky_pic, forgotten_sky_pic_end;
extern char forgotten_sky_map, forgotten_sky_map_end;
extern char title_bg_pic, title_bg_pic_end;
extern char title_bg_map, title_bg_map_end;
extern char player_pic, player_pic_end;
extern char enemies_pic, enemies_pic_end;
extern char sfx_sword_brr, sfx_sword_brr_end;
extern char sfx_hit_brr, sfx_hit_brr_end;
extern char theme_brr, theme_brr_end;

GameState current_state = STATE_TITLE;
Player player;
Enemy enemies[ENEMY_COUNT];
s16 camera_x = 0;

/*
 * VRAM word addresses (Mode 1)
 *   0x0000 BG1 tiles (<=1024)   0x4000 OBJ tiles (256)   0x5000 BG2 tiles
 *   0x6000 BG3 font             0x6800 BG1 map  0x6C00 BG2 map  0x7000 BG3 map
 */
#define BG1_TILE_ADDR     0x0000
#define SPRITE_TILE_ADDR  0x4000
#define BG2_TILE_ADDR     0x5000
#define HUD_TILE_ADDR     0x6000
#define BG1_MAP_ADDR      0x6800
#define BG2_MAP_ADDR      0x6C00
#define HUD_MAP_ADDR      0x7000

/* Sheets are 128x64: 8 frames of 32x32. Frame f -> tile ((f>>2)*64)+((f&3)*4) */
#define FRAME_TILE(f)     ((((f) >> 2) << 6) + (((f) & 3) << 2))
#define PLAYER_TILES      128
#define ENEMY_TILE_BASE   128

#define MAIN_PAL   0     /* sprite palette 0 = master trio palette */
#define FLASH_PAL  1     /* sprite palette 1 = white hit flash     */

/* OAM ids: player = 0, slash fx = 4, enemy i = 8 + i*4 */
#define SLASH_OAM       4
#define ENEMY_OAM(i)    (8 + ((i) << 2))

/* Sound table order == spcSetSoundEntry order below */
#define SND_SWORD 0
#define SND_HIT   1
#define SND_THEME 2

#define OVERLAP(a0, a1, b0, b1) ((a0) < (b1) && (b0) < (a1))

/* Per-type data: Soldier, Wraith, Hound, Boss */
static const u8 E_HP[4]   = { 30, 25, 20, 120 };
static const u8 E_SPD[4]  = {  1,  2,  2,   2 };
static const u8 E_DMG[4]  = { 12, 10, 10,  16 };
static const u8 E_L[4]    = {  8,  6,  2,   4 };  /* hurtbox offsets in sprite */
static const u8 E_R[4]    = { 24, 26, 30,  28 };
static const u8 E_T[4]    = {  4,  4, 14,   2 };
static const u8 E_B[4]    = { 31, 28, 31,  31 };
static const s8 BOB[8]    = { 0, 1, 2, 3, 3, 2, 1, 0 };

static u16 frame_ctr;
static u8 hitstop;
static u8 shake;
static u8 kills;
static u8 parry_flash;
static u8 boss_announced;
static u8 msg_id;        /* 0 none, 1 banner, 2 parry, 3 boss */
static u8 msg_timer;
static u8 title_blink;
static brrsamples sword_sound;
static brrsamples hit_sound;
static brrsamples theme_sound;

static GameState last_hud_state = (GameState)0xFF;
static u8 last_hud_hp = 0xFF;
static u8 last_hud_boss_hp = 0xFF;
static u8 last_hud_guard = 0xFF;
static u8 last_hud_boss_vis = 0xFF;
static u8 last_hud_kills = 0xFF;
static u8 last_hud_msg = 0xFF;

static s16 iabs16(s16 v) {
    return (v < 0) ? -v : v;
}

/* ------------------------------------------------------------------ */
/* Graphics loading                                                    */
/* ------------------------------------------------------------------ */
static void load_level_background(void) {
    bgInitTileSet(0, &forgotten_pass_pic, &master_pal, 0,
                  (&forgotten_pass_pic_end - &forgotten_pass_pic),
                  (&master_pal_end - &master_pal),
                  BG_16COLORS, BG1_TILE_ADDR);
    bgInitMapSet(0, &forgotten_pass_map,
                 (&forgotten_pass_map_end - &forgotten_pass_map),
                 SC_32x32, BG1_MAP_ADDR);

    bgInitTileSet(1, &forgotten_sky_pic, &master_pal, 0,
                  (&forgotten_sky_pic_end - &forgotten_sky_pic),
                  (&master_pal_end - &master_pal),
                  BG_16COLORS, BG2_TILE_ADDR);
    bgInitMapSet(1, &forgotten_sky_map,
                 (&forgotten_sky_map_end - &forgotten_sky_map),
                 SC_32x32, BG2_MAP_ADDR);
    bgSetEnable(0);
    bgSetEnable(1);
}

static void load_title_background(void) {
    bgInitTileSet(0, &title_bg_pic, &master_pal, 0,
                  (&title_bg_pic_end - &title_bg_pic),
                  (&master_pal_end - &master_pal),
                  BG_16COLORS, BG1_TILE_ADDR);
    bgInitMapSet(0, &title_bg_map,
                 (&title_bg_map_end - &title_bg_map),
                 SC_32x32, BG1_MAP_ADDR);
    bgSetEnable(0);
    bgSetDisable(1);
}

static void load_graphics(void) {
    /* Player tiles + master palette -> sprite palette 0 */
    oamInitGfxSet(&player_pic, (&player_pic_end - &player_pic),
                  &master_pal, (&master_pal_end - &master_pal),
                  MAIN_PAL, SPRITE_TILE_ADDR, OBJ_SIZE16_L32);

    /* Enemy tiles directly after the player's 128 tiles */
    dmaCopyVram(&enemies_pic, SPRITE_TILE_ADDR + ENEMY_TILE_BASE * 16,
                (&enemies_pic_end - &enemies_pic));

    /* White flash palette -> sprite palette 1 (CGRAM 128 + 16) */
    dmaCopyCGram(&flash_pal, 128 + FLASH_PAL * 16,
                 (&flash_pal_end - &flash_pal));
}

/* ------------------------------------------------------------------ */
/* Level setup                                                         */
/* ------------------------------------------------------------------ */
static void spawn_enemy(u8 i, s16 x, u8 type) {
    enemies[i].type = type;
    enemies[i].x = x;
    enemies[i].y = (type == ENEMY_WRAITH) ? 110 : GROUND_Y;
    enemies[i].base_y = enemies[i].y;
    enemies[i].vx = E_SPD[type];
    enemies[i].dash = 0;
    enemies[i].hp = E_HP[type];
    enemies[i].max_hp = E_HP[type];
    enemies[i].active = 1;
    enemies[i].state = ES_IDLE;
    enemies[i].timer = 0;
    enemies[i].hit_timer = 0;
    enemies[i].dealt = 0;
    enemies[i].facing = 1;
    enemies[i].knock = 0;
}

static void init_level_1(void) {
    u8 i;

    setScreenOff();
    load_level_background();
    setScreenOn();
    player.x = 32;
    player.y = GROUND_Y;
    player.vx = 0;
    player.vy = 0;
    player.hp = 100;
    player.max_hp = 100;
    player.facing = 0;
    player.on_ground = 1;
    player.attacking = 0;
    player.attack_timer = 0;
    player.blocking = 0;
    player.guard_timer = 255;
    player.invuln_timer = 0;
    player.hurt_timer = 0;
    player.knock = 0;
    player.swing_hits = 0;
    player.anim_frame = PLAYER_FRAME_IDLE;
    player.anim_timer = 0;
    camera_x = 0;

    for (i = 0; i < ENEMY_COUNT; i++) {
        enemies[i].active = 0;
    }

    /* Difficulty ramps: soldiers -> hound -> wraith -> mixed -> boss */
    spawn_enemy(0, 210, ENEMY_SOLDIER);
    spawn_enemy(1, 340, ENEMY_HOUND);
    spawn_enemy(2, 450, ENEMY_SOLDIER);
    spawn_enemy(3, 560, ENEMY_WRAITH);
    spawn_enemy(4, 660, ENEMY_SOLDIER);
    spawn_enemy(5, 740, ENEMY_HOUND);
    spawn_enemy(6, 800, ENEMY_WRAITH);
    spawn_enemy(BOSS_INDEX, 920, ENEMY_BOSS);

    kills = 0;
    hitstop = 0;
    shake = 0;
    parry_flash = 0;
    boss_announced = 0;
    msg_id = 1;
    msg_timer = 110;
    last_hud_state = (GameState)0xFF;
}

/* ------------------------------------------------------------------ */
/* Combat helpers                                                      */
/* ------------------------------------------------------------------ */
/* returns 0 = hurt, 1 = blocked, 2 = parried, 3 = ignored (i-frames) */
static u8 hurt_player(u8 dmg, s16 src_x) {
    s8 dir;

    if (player.invuln_timer > 0) return 3;
    dir = (player.x < src_x) ? -1 : 1;

    if (player.blocking) {
        if (player.guard_timer <= PARRY_WINDOW) {
            player.invuln_timer = 20;
            parry_flash = 6;
            hitstop = 6;
            shake = 3;
            msg_id = 2;
            msg_timer = 40;
            spcPlaySoundV(SND_SWORD, 15);
            return 2;
        }
        dmg = (dmg + 3) >> 2;
        player.knock = dir * 3;
        player.invuln_timer = 12;
        spcPlaySoundV(SND_HIT, 6);
        if (player.hp > dmg) player.hp -= dmg; else player.hp = 1;
        return 1;
    }

    if (player.hp > dmg) player.hp -= dmg; else player.hp = 0;
    player.invuln_timer = INVULN_FRAMES;
    player.hurt_timer = HURT_FRAMES;
    player.knock = dir * 4;
    player.attacking = 0;
    player.vy = -4;
    player.on_ground = 0;
    shake = 5;
    spcPlaySoundV(SND_HIT, 15);
    if (player.hp == 0) {
        current_state = STATE_GAMEOVER;
    }
    return 0;
}

static void kill_enemy(u8 i) {
    enemies[i].active = 0;
    if (kills < 99) kills++;
    if (player.hp + KILL_HEAL < player.max_hp) player.hp += KILL_HEAL;
    else player.hp = player.max_hp;
    if (enemies[i].type == ENEMY_BOSS) {
        current_state = STATE_LEVEL_CLEAR;
    }
}

static void check_player_attack(void) {
    u8 i;
    u8 bit;
    u8 t;
    s16 ax0, ax1, ay0, ay1;
    s16 ex0, ex1, ey0, ey1;

    if (!player.attacking) return;
    if (player.attack_timer > ATTACK_ACTIVE_HI || player.attack_timer < ATTACK_ACTIVE_LO) return;

    if (player.facing) { ax0 = player.x - 8;  ax1 = player.x + 14; }
    else               { ax0 = player.x + 18; ax1 = player.x + 40; }
    ay0 = player.y + 4;
    ay1 = player.y + 27;

    for (i = 0; i < ENEMY_COUNT; i++) {
        if (!enemies[i].active) continue;
        bit = (u8)(1 << i);
        if (player.swing_hits & bit) continue;

        t = enemies[i].type;
        ex0 = enemies[i].x + E_L[t];
        ex1 = enemies[i].x + E_R[t];
        ey0 = enemies[i].y + E_T[t];
        ey1 = enemies[i].y + E_B[t];
        if (!(OVERLAP(ax0, ax1, ex0, ex1) && OVERLAP(ay0, ay1, ey0, ey1))) continue;

        player.swing_hits |= bit;
        if (enemies[i].hp > PLAYER_DAMAGE) enemies[i].hp -= PLAYER_DAMAGE;
        else enemies[i].hp = 0;

        enemies[i].hit_timer = 5;
        hitstop = 4;
        shake = 3;
        spcPlaySoundV(SND_HIT, 15);

        if (enemies[i].hp == 0) {
            kill_enemy(i);
            if (current_state == STATE_LEVEL_CLEAR) return;
            continue;
        }

        enemies[i].knock = (t == ENEMY_BOSS) ? 2 : 5;
        if (player.facing) enemies[i].knock = -enemies[i].knock;

        /* The Gatekeeper has super-armor while winding up or attacking */
        if (t != ENEMY_BOSS ||
            (enemies[i].state != ES_WINDUP && enemies[i].state != ES_ATTACK)) {
            enemies[i].state = ES_STUN;
            enemies[i].timer = HIT_STUN;
            enemies[i].dealt = 1;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Player                                                              */
/* ------------------------------------------------------------------ */
static void update_player(u16 pad, u16 down) {
    u8 can_act;

    player.vx = 0;
    can_act = (player.hurt_timer == 0) ? 1 : 0;

    if (down & KEY_R) player.guard_timer = 0;
    else if ((pad & KEY_R) && player.guard_timer < 255) player.guard_timer++;

    player.blocking = (can_act && (pad & KEY_R) && !player.attacking && player.on_ground) ? 1 : 0;

    if (can_act && !player.blocking) {
        if (pad & KEY_LEFT)  { player.vx = -PLAYER_SPEED; player.facing = 1; }
        if (pad & KEY_RIGHT) { player.vx =  PLAYER_SPEED; player.facing = 0; }

        if ((down & KEY_B) && player.on_ground) {
            player.vy = JUMP_SPEED;
            player.on_ground = 0;
        }

        if ((down & KEY_Y) && !player.attacking) {
            player.attacking = 1;
            player.attack_timer = ATTACK_FRAMES;
            player.swing_hits = 0;
            spcPlaySoundV(SND_SWORD, 12);
        }
    }

    /* Variable jump height: releasing B early cuts the rise */
    if (!(pad & KEY_B) && player.vy < JUMP_CUT) player.vy = JUMP_CUT;

    if (player.attacking) {
        player.attack_timer--;
        if (player.attack_timer == 0) player.attacking = 0;
    }
    if (player.hurt_timer > 0) player.hurt_timer--;

    if (player.knock != 0) {
        player.x += player.knock;
        if (frame_ctr & 1) {
            if (player.knock > 0) player.knock--; else player.knock++;
        }
    }

    player.x += player.vx;
    player.vy += 1;
    player.y += player.vy;

    if (player.y >= GROUND_Y) {
        player.y = GROUND_Y;
        player.vy = 0;
        player.on_ground = 1;
    }

    if (player.x < 8)                 player.x = 8;
    if (player.x > LEVEL_WIDTH - 64)  player.x = LEVEL_WIDTH - 64;

    camera_x = player.x - 112;
    if (camera_x < 0)          camera_x = 0;
    if (camera_x > CAMERA_MAX) camera_x = CAMERA_MAX;

    if (player.invuln_timer > 0) player.invuln_timer--;

    /* Animation state */
    if (player.attacking) {
        if (player.attack_timer > ATTACK_ACTIVE_HI)      player.anim_frame = PLAYER_FRAME_WIND;
        else if (player.attack_timer >= ATTACK_ACTIVE_LO) player.anim_frame = PLAYER_FRAME_STRIKE;
        else                                              player.anim_frame = PLAYER_FRAME_IDLE;
        player.anim_timer = 0;
    } else if (player.blocking) {
        player.anim_frame = PLAYER_FRAME_GUARD;
    } else if (!player.on_ground) {
        player.anim_frame = PLAYER_FRAME_JUMP;
    } else if (player.vx != 0) {
        player.anim_timer++;
        if (player.anim_timer >= 8) {
            player.anim_timer = 0;
            player.anim_frame = (player.anim_frame == PLAYER_FRAME_WALK1)
                              ? PLAYER_FRAME_WALK2
                              : PLAYER_FRAME_WALK1;
        }
        if (player.anim_frame != PLAYER_FRAME_WALK1 && player.anim_frame != PLAYER_FRAME_WALK2)
            player.anim_frame = PLAYER_FRAME_WALK1;
    } else {
        player.anim_frame = PLAYER_FRAME_IDLE;
        player.anim_timer = 0;
    }
}

/* ------------------------------------------------------------------ */
/* Enemies                                                             */
/* ------------------------------------------------------------------ */
static void enemy_attack_hit(u8 i) {
    Enemy *e;
    s16 ax0, ax1, ay0, ay1;
    s16 px0, px1, py0, py1;
    u8 dmg;
    u8 r;

    e = &enemies[i];
    if (e->dealt) return;

    if (e->type == ENEMY_SOLDIER) {                 /* spear reach */
        if (e->facing) { ax0 = e->x - 12; ax1 = e->x + 12; }
        else           { ax0 = e->x + 20; ax1 = e->x + 44; }
        ay0 = e->y + 10;
        ay1 = e->y + 24;
    } else if (e->type == ENEMY_BOSS && e->dash == 0) { /* ground slam */
        ax0 = e->x - 14; ax1 = e->x + 46;
        ay0 = e->y + 14; ay1 = e->y + 34;
    } else {                                           /* body charge */
        ax0 = e->x + 2;  ax1 = e->x + 30;
        ay0 = e->y + E_T[e->type];
        ay1 = e->y + 31;
    }

    px0 = player.x + 10; px1 = player.x + 22;
    py0 = player.y + 8;  py1 = player.y + 31;
    if (!(OVERLAP(ax0, ax1, px0, px1) && OVERLAP(ay0, ay1, py0, py1))) return;

    dmg = E_DMG[e->type];
    if (e->type == ENEMY_BOSS && e->dash == 0) dmg = 22;

    r = hurt_player(dmg, e->x + 16);
    if (r == 3) return;
    e->dealt = 1;
    if (r == 2) {                                   /* parried! */
        e->state = ES_STUN;
        e->timer = (e->type == ENEMY_BOSS) ? 30 : PARRY_STUN;
        e->hit_timer = 6;
        e->knock = e->facing ? 4 : -4;
    } else if (r == 1) {
        e->knock = e->facing ? 3 : -3;
    }
}

static void update_enemy(u8 i) {
    Enemy *e;
    s16 dx, adx;
    s16 ty;
    u8 rage;

    e = &enemies[i];
    if (!e->active) return;
    if (e->hit_timer > 0) e->hit_timer--;

    dx = player.x - e->x;
    adx = iabs16(dx);
    rage = (e->type == ENEMY_BOSS && e->hp <= (e->max_hp >> 1)) ? 1 : 0;

    if (e->knock != 0) {
        e->x += e->knock;
        if (frame_ctr & 1) {
            if (e->knock > 0) e->knock--; else e->knock++;
        }
    }

    /* Wraith hover / return to height outside of its swoop */
    if (e->type == ENEMY_WRAITH && e->state != ES_ATTACK) {
        ty = e->base_y + BOB[(frame_ctr >> 3) & 7];
        if (e->y < ty) e->y++;
        else if (e->y > ty) e->y--;
    }

    if (e->state == ES_IDLE) {
        if (e->type == ENEMY_BOSS) {
            if (player.x > BOSS_ARENA_X) e->state = ES_CHASE;
        } else if (adx < CHASE_RANGE) {
            e->state = ES_CHASE;
        }
    } else if (e->state == ES_CHASE) {
        e->facing = (dx < 0) ? 1 : 0;
        if (adx > 18) {
            e->x += (dx < 0) ? -(e->vx + rage) : (e->vx + rage);
        }
        if (e->type == ENEMY_SOLDIER && adx < 40) {
            e->state = ES_WINDUP; e->timer = 22;
        } else if (e->type == ENEMY_HOUND && adx < 110) {
            e->state = ES_WINDUP; e->timer = 16;
        } else if (e->type == ENEMY_WRAITH && adx < 100) {
            e->state = ES_WINDUP; e->timer = 20;
        } else if (e->type == ENEMY_BOSS && (adx < 64 || (rage && adx < 160))) {
            e->state = ES_WINDUP; e->timer = rage ? 18 : 26;
        }
    } else if (e->state == ES_WINDUP) {
        /* telegraph: sprite blinks white (see draw_sprites) */
        e->timer--;
        if (e->timer == 0) {
            e->state = ES_ATTACK;
            e->dealt = 0;
            e->dash = 0;
            if (e->type == ENEMY_SOLDIER) {
                e->timer = 10;
            } else if (e->type == ENEMY_HOUND) {
                e->timer = 16; e->dash = e->facing ? -4 : 4;
            } else if (e->type == ENEMY_WRAITH) {
                e->timer = 22; e->dash = e->facing ? -3 : 3;
            } else {
                if (adx < 64) { e->timer = 10; }
                else { e->timer = 20; e->dash = e->facing ? -4 : 4; }
            }
        }
    } else if (e->state == ES_ATTACK) {
        e->x += e->dash;
        if (e->type == ENEMY_WRAITH) {
            ty = player.y;
            if (e->y < ty) e->y += 3;
        }
        enemy_attack_hit(i);
        e->timer--;
        if (e->timer == 0) {
            e->state = ES_RECOVER;
            if (e->type == ENEMY_SOLDIER)      e->timer = 30;
            else if (e->type == ENEMY_HOUND)   e->timer = 40;
            else if (e->type == ENEMY_WRAITH)  e->timer = 36;
            else                               e->timer = rage ? 24 : 40;
            e->dash = 0;
        }
    } else if (e->state == ES_RECOVER) {
        e->timer--;
        if (e->timer == 0) e->state = ES_CHASE;
    } else { /* ES_STUN */
        e->timer--;
        if (e->timer == 0) e->state = ES_CHASE;
    }

    if (e->x < 8) e->x = 8;
    if (e->x > LEVEL_WIDTH - 40) e->x = LEVEL_WIDTH - 40;
}

/* ------------------------------------------------------------------ */
/* Drawing                                                             */
/* ------------------------------------------------------------------ */
static void draw_sprites(void) {
    u8 i;
    u8 id;
    u8 row;
    u8 pal;
    s16 sx;
    s16 fx;
    u8 hide_player;

    /* Blink during invulnerability frames (not while a parry flash plays) */
    hide_player = (player.invuln_timer > 0 && parry_flash == 0 && player.blocking == 0 &&
                   (player.invuln_timer & 2) != 0) ? 1 : 0;

    sx = player.x - camera_x;
    if (hide_player) {
        oamSetEx(0, OBJ_LARGE, OBJ_HIDE);
    } else {
        pal = (parry_flash > 0) ? FLASH_PAL : MAIN_PAL;
        oamSet(0, sx, player.y, 3, player.facing, 0,
               FRAME_TILE(player.anim_frame), pal);
        oamSetEx(0, OBJ_LARGE, OBJ_SHOW);
    }

    /* Slash arc overlay during the active frames of the swing */
    if (player.attacking && player.attack_timer <= ATTACK_ACTIVE_HI &&
        player.attack_timer >= ATTACK_ACTIVE_LO) {
        fx = player.facing ? (sx - 12) : (sx + 12);
        oamSet(SLASH_OAM, fx, player.y, 3, player.facing, 0,
               FRAME_TILE(PLAYER_FRAME_FX), MAIN_PAL);
        oamSetEx(SLASH_OAM, OBJ_LARGE, OBJ_SHOW);
    } else {
        oamSetEx(SLASH_OAM, OBJ_LARGE, OBJ_HIDE);
    }

    /* Enemies: art faces right, hardware flip toward the player */
    for (i = 0; i < ENEMY_COUNT; i++) {
        id = ENEMY_OAM(i);
        sx = enemies[i].x - camera_x;

        if (!enemies[i].active || sx < -32 || sx > SCREEN_WIDTH) {
            oamSetEx(id, OBJ_LARGE, OBJ_HIDE);
        } else {
            if (enemies[i].state == ES_WINDUP || enemies[i].state == ES_ATTACK) row = 1;
            else row = (u8)((frame_ctr >> 4) & 1);

            pal = MAIN_PAL;
            if (enemies[i].hit_timer > 0) pal = FLASH_PAL;
            if (enemies[i].state == ES_WINDUP && (enemies[i].timer & 2)) pal = FLASH_PAL;

            oamSet(id, sx, enemies[i].y, 2, enemies[i].facing, 0,
                   ENEMY_TILE_BASE + (row << 6) + (enemies[i].type << 2), pal);
            oamSetEx(id, OBJ_LARGE, OBJ_SHOW);
        }
    }
}

static void hide_sprites(void) {
    u8 i;

    oamSetEx(0, OBJ_LARGE, OBJ_HIDE);
    oamSetEx(SLASH_OAM, OBJ_LARGE, OBJ_HIDE);
    for (i = 0; i < ENEMY_COUNT; i++) {
        oamSetEx(ENEMY_OAM(i), OBJ_LARGE, OBJ_HIDE);
    }
}

/* ------------------------------------------------------------------ */
/* HUD (BG3 text)                                                      */
/* ------------------------------------------------------------------ */
static void draw_num3(u16 x, u16 y, u8 val) {
    char buf[4];
    buf[0] = (val >= 100) ? ('0' + (val / 100)) : ' ';
    buf[1] = (val >= 10)  ? ('0' + ((val / 10) % 10)) : ' ';
    buf[2] = '0' + (val % 10);
    buf[3] = '\0';
    consoleDrawText(x, y, buf);
}

static void draw_bar(u16 x, u16 y, u8 val, u8 maxv, u8 cells) {
    char buf[17];
    u8 k;
    u8 filled;

    filled = (u8)((((u16)val * cells) + maxv - 1) / maxv);
    for (k = 0; k < cells; k++) buf[k] = (k < filled) ? '#' : '-';
    buf[cells] = '\0';
    consoleDrawText(x, y, buf);
}

static void clear_text(void) {
    static const u8 rows[11] = { 1, 2, 3, 4, 5, 12, 13, 14, 15, 25, 26 };
    u8 k;
    for (k = 0; k < 11; k++) {
        consoleDrawText(0, rows[k], "                                ");
    }
}

static void update_hud(void) {
    u8 boss_hp;
    u8 boss_vis;
    u8 shown_msg;

    boss_hp = enemies[BOSS_INDEX].active ? enemies[BOSS_INDEX].hp : 0;
    boss_vis = (enemies[BOSS_INDEX].active && player.x > BOSS_ARENA_X) ? 1 : 0;
    shown_msg = (msg_timer > 0) ? msg_id : 0;

    if (current_state == last_hud_state &&
        player.hp == last_hud_hp &&
        boss_hp == last_hud_boss_hp &&
        player.blocking == last_hud_guard &&
        boss_vis == last_hud_boss_vis &&
        kills == last_hud_kills &&
        shown_msg == last_hud_msg) {
        return;
    }

    clear_text();

    if (current_state == STATE_TITLE) {
        consoleDrawText(8, 3, "THE SILENT SWORD");
        consoleDrawText(4, 5, "- DARK FANTASY ACTION -");
        consoleDrawText(4, 26, "B JUMP  Y SWORD  R GUARD");
        title_blink = 0xFF;                   /* force blink redraw */
    } else if (current_state == STATE_PLAYING || current_state == STATE_PAUSED) {
        consoleDrawText(1, 1, "HP");
        draw_bar(4, 1, player.hp, player.max_hp, 10);
        if (player.blocking) consoleDrawText(15, 1, "GUARD");
        consoleDrawText(21, 1, "KILLS");
        draw_num3(27, 1, kills);
        if (boss_vis) {
            consoleDrawText(1, 2, "GATEKEEPER");
            draw_bar(12, 2, boss_hp, E_HP[ENEMY_BOSS], 12);
        }
        if (shown_msg == 1) consoleDrawText(7, 4, "THE FORGOTTEN PASS");
        else if (shown_msg == 2) consoleDrawText(12, 4, "PARRY!");
        else if (shown_msg == 3) consoleDrawText(4, 4, "THE GATEKEEPER AWAKENS");
        if (current_state == STATE_PAUSED) {
            consoleDrawText(12, 13, "PAUSED");
        }
    } else if (current_state == STATE_GAMEOVER) {
        consoleDrawText(8, 12, "YOU HAVE FALLEN");
        consoleDrawText(10, 14, "PRESS START");
    } else if (current_state == STATE_LEVEL_CLEAR) {
        consoleDrawText(6, 12, "THE GATEKEEPER FALLS");
        consoleDrawText(10, 13, "STAGE CLEAR");
        consoleDrawText(10, 15, "PRESS START");
    }

    last_hud_state = current_state;
    last_hud_hp = player.hp;
    last_hud_boss_hp = boss_hp;
    last_hud_guard = player.blocking;
    last_hud_boss_vis = boss_vis;
    last_hud_kills = kills;
    last_hud_msg = shown_msg;
}

static void update_title_blink(void) {
    u8 on;
    on = (u8)((frame_ctr >> 5) & 1);
    if (on == title_blink) return;
    title_blink = on;
    consoleDrawText(10, 25, on ? "PRESS START" : "           ");
}

/* ------------------------------------------------------------------ */
/* State flow                                                          */
/* ------------------------------------------------------------------ */
static void go_title(void) {
    hide_sprites();
    setScreenOff();
    load_title_background();
    setScreenOn();
    camera_x = 0;
    bgSetScroll(0, 0, 0);
    bgSetScroll(1, 0, 0);
    msg_timer = 0;
    current_state = STATE_TITLE;
    last_hud_state = (GameState)0xFF;
}

void main(void) {
    u16 pad;
    u16 down;
    u8 i;

    spcBoot();
    spcAllocateSoundRegion(160);

    consoleInit();
    consoleSetTextMapPtr(HUD_MAP_ADDR);
    consoleSetTextGfxPtr(HUD_TILE_ADDR);
    consoleInitDefaultText(0);

    /* Registration order defines the sound ids (SND_SWORD, SND_HIT, SND_THEME) */
    spcSetSoundEntry(12, 8, 4,
                     (&sfx_sword_brr_end - &sfx_sword_brr),
                     &sfx_sword_brr, &sword_sound);
    spcSetSoundEntry(15, 8, 4,
                     (&sfx_hit_brr_end - &sfx_hit_brr),
                     &sfx_hit_brr, &hit_sound);
    spcSetSoundEntry(5, 8, 3,
                     (&theme_brr_end - &theme_brr),
                     &theme_brr, &theme_sound);

    load_graphics();
    hide_sprites();

    /* Mode 1: BG1 foreground, BG2 sky (level only), BG3 = HUD text on top */
    setMode(BG_MODE1, BG3_MODE1_PRIORITY_HIGH);
    bgSetMapPtr(2, HUD_MAP_ADDR, SC_32x32);
    bgSetScroll(2, 0, 0);
    bgSetScroll(0, 0, 0);
    bgSetScroll(1, 0, 0);
    bgSetEnable(2);
    load_title_background();
    setScreenOn();

    for (i = 0; i < ENEMY_COUNT; i++) enemies[i].active = 0;
    player.hp = 0;
    player.max_hp = 100;
    current_state = STATE_TITLE;
    title_blink = 0xFF;
    spcPlaySoundV(SND_THEME, 10);
    update_hud();

    while (1) {
        pad  = padsCurrent(0);
        down = padsDown(0);
        frame_ctr++;

        if (msg_timer > 0) msg_timer--;
        if (parry_flash > 0) parry_flash--;

        if (current_state == STATE_TITLE) {
            update_title_blink();
            if (down & (KEY_START | KEY_A)) {
                init_level_1();
                current_state = STATE_PLAYING;
            }
        } else if (current_state == STATE_PLAYING) {
            if (down & KEY_START) {
                current_state = STATE_PAUSED;
            } else if (hitstop > 0) {
                hitstop--;                    /* freeze for impact feel */
            } else {
                update_player(pad, down);
                check_player_attack();
                for (i = 0; i < ENEMY_COUNT; i++) {
                    if (current_state != STATE_PLAYING) break;
                    update_enemy(i);
                }
                if (!boss_announced && player.x > BOSS_ARENA_X - 120) {
                    boss_announced = 1;
                    msg_id = 3;
                    msg_timer = 100;
                }
            }
            if (shake > 0) shake--;
            bgSetScroll(0, camera_x, (shake & 1) ? 2 : 0);
            bgSetScroll(1, camera_x >> 1, 0);
            draw_sprites();
        } else if (current_state == STATE_PAUSED) {
            if (down & KEY_START) {
                current_state = STATE_PLAYING;
            }
        } else {
            if (down & (KEY_START | KEY_A)) {
                go_title();
            }
        }

        update_hud();
        spcProcess();
        WaitForVBlank();
        oamUpdate();
    }
}
