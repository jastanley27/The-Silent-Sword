/*
 * THE SILENT SWORD - Level 1: THE FORGOTTEN PASS / Level 2: THE ASHEN KEEP
 * Parallax sky (BG2) + ruined foreground (BG1) + BG3 text HUD.
 * Combat: telegraphed enemy attacks, guard + parry, dash, dive strike (Y in
 * the air), sword wave (X, costs ember), hit-stop, shake.
 * Two stages: the Forgotten Pass and the Ashen Keep.
 * Music = tracker module (soundbank), effects = streamed BRR samples.
 * Palette: WS Color Trio #179 (see tools_art.py).
 */
#include <snes.h>
#include "game.h"

#ifndef BG3_MODE1_PRIORITY_HIGH
#define BG3_MODE1_PRIORITY_HIGH 0x08
#endif

#define SNES_RGB(r, g, b) ((u16)(((b) & 31) << 10) | (((g) & 31) << 5) | ((r) & 31))

/* Graphics + audio exported from data.asm / soundbank */
extern char master_pal, master_pal_end;
extern char flash_pal, flash_pal_end;
extern char forgotten_pass_pic, forgotten_pass_pic_end;
extern char forgotten_pass_map, forgotten_pass_map_end;
extern char forgotten_sky_pic, forgotten_sky_pic_end;
extern char forgotten_sky_map, forgotten_sky_map_end;
extern char ashen_pass_pic, ashen_pass_pic_end;
extern char ashen_pass_map, ashen_pass_map_end;
extern char ashen_sky_pic, ashen_sky_pic_end;
extern char ashen_sky_map, ashen_sky_map_end;
extern char enemies2_pic, enemies2_pic_end;
extern char title_bg_pic, title_bg_pic_end;
extern char title_bg_map, title_bg_map_end;
extern char player_pic, player_pic_end;
extern char enemies_pic, enemies_pic_end;
extern char sfx_sword_brr, sfx_sword_brr_end;
extern char sfx_hit_brr, sfx_hit_brr_end;
extern char SOUNDBANK__;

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
#define ENEMY_TILE_BASE   128

#define MAIN_PAL   0     /* sprite palette 0 = master trio palette */
#define FLASH_PAL  1     /* sprite palette 1 = white hit flash     */
#define BLADE_PAL  2     /* sprite palette 2 = upgraded blade FX   */
#define HURT_PAL   3     /* sprite palette 3 = crimson hurt flash  */

/* OAM ids: player = 0, slash fx = 4, enemy i = 8 + i*4 */
#define SLASH_OAM       4
#define WAVE_OAM        40
#define ENEMY_OAM(i)    (8 + ((i) << 2))

/* PVSnesLib: sound index 0 = the LAST sound registered, 1 = the one before. */
#define SND_SWORD 0
#define SND_HIT   1

#define ENEMY_SHEET_BYTES 4096
#define DASH_SPEED        4
#define DASH_FRAMES       10
#define DASH_COOLDOWN     28

#define OVERLAP(a0, a1, b0, b1) ((a0) < (b1) && (b0) < (a1))

static const u8 E_SPD[4]  = {  1,  2,  2,   2 };
static const u8 E_DMG[4]  = { 12, 10, 10,  16 };
static const u8 E_L[4]    = {  8,  6,  2,   4 };
static const u8 E_R[4]    = { 24, 26, 30,  28 };
static const u8 E_T[4]    = {  4,  4, 14,   2 };
static const u8 E_B[4]    = { 31, 28, 31,  31 };
static const s8 BOB[8]    = { 0, 1, 2, 3, 3, 2, 1, 0 };

static const s16 LV_X[2 * ENEMY_COUNT] = {
    210, 340, 450, 560, 660, 740, 800, 920,
    200, 310, 410, 500, 590, 690, 790, 930
};
static const u8 LV_T[2 * ENEMY_COUNT] = {
    ENEMY_SOLDIER, ENEMY_HOUND, ENEMY_SOLDIER, ENEMY_WRAITH,
    ENEMY_SOLDIER, ENEMY_HOUND, ENEMY_WRAITH, ENEMY_BOSS,
    ENEMY_WRAITH, ENEMY_SOLDIER, ENEMY_HOUND, ENEMY_SOLDIER,
    ENEMY_WRAITH, ENEMY_HOUND, ENEMY_SOLDIER, ENEMY_BOSS
};

static u16 frame_ctr;
static u8 hitstop;
static u8 shake;
static u8 kills;
static u8 parry_flash;
static u8 hurt_flash;
static u8 last_dmg_taken;
static u8 boss_announced;
static u8 msg_id;        /* 0 none, 1 banner, 2 parry, 3 boss, 4 hurt */
static u8 msg_timer;
static u8 title_blink;
static u8 wave_active;
static s16 wave_x, wave_y;
static s8 wave_dir;
static u8 wave_dist;
static u8 current_level;
static u8 weapon_tier;
static brrsamples sword_sound;
static brrsamples hit_sound;

static GameState last_hud_state = (GameState)0xFF;
static u8 last_hud_hp = 0xFF;
static u8 last_hud_boss_hp = 0xFF;
static u8 last_hud_guard = 0xFF;
static u8 last_hud_boss_vis = 0xFF;
static u8 last_hud_kills = 0xFF;
static u8 last_hud_msg = 0xFF;
static u8 last_hud_ember = 0xFF;
static u8 last_hud_hurt = 0xFF;

static s16 iabs16(s16 v) {
    return (v < 0) ? -v : v;
}

static void add_ember(u8 v) {
    if (player.ember + v > 100) player.ember = 100;
    else player.ember += v;
}

static void setup_hud_palette(void) {
    setPaletteColor(1, SNES_RGB(31, 31, 31));
    setPaletteColor(2, SNES_RGB(28, 22, 10));
    setPaletteColor(3, SNES_RGB(4, 4, 6));
}

static void play_sfx(u8 id, u8 vol) {
    spcPlaySoundV(id, vol);
    spcProcess();
}

/* ------------------------------------------------------------------ */
/* Graphics loading                                                    */
/* ------------------------------------------------------------------ */
static void load_level_background(u8 level) {
    if (level == 1) {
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
        dmaCopyVram(&enemies_pic, SPRITE_TILE_ADDR + ENEMY_TILE_BASE * 16,
                    ENEMY_SHEET_BYTES);
    } else {
        bgInitTileSet(0, &ashen_pass_pic, &master_pal, 0,
                      (&ashen_pass_pic_end - &ashen_pass_pic),
                      (&master_pal_end - &master_pal),
                      BG_16COLORS, BG1_TILE_ADDR);
        bgInitMapSet(0, &ashen_pass_map,
                     (&ashen_pass_map_end - &ashen_pass_map),
                     SC_32x32, BG1_MAP_ADDR);
        bgInitTileSet(1, &ashen_sky_pic, &master_pal, 0,
                      (&ashen_sky_pic_end - &ashen_sky_pic),
                      (&master_pal_end - &master_pal),
                      BG_16COLORS, BG2_TILE_ADDR);
        bgInitMapSet(1, &ashen_sky_map,
                     (&ashen_sky_map_end - &ashen_sky_map),
                     SC_32x32, BG2_MAP_ADDR);
        dmaCopyVram(&enemies2_pic, SPRITE_TILE_ADDR + ENEMY_TILE_BASE * 16,
                    ENEMY_SHEET_BYTES);
    }
    setup_hud_palette();
    bgSetEnable(0);
    bgSetEnable(1);
    bgSetEnable(2);
}

static void load_title_background(void) {
    bgInitTileSet(0, &title_bg_pic, &master_pal, 0,
                  (&title_bg_pic_end - &title_bg_pic),
                  (&master_pal_end - &master_pal),
                  BG_16COLORS, BG1_TILE_ADDR);
    bgInitMapSet(0, &title_bg_map,
                 (&title_bg_map_end - &title_bg_map),
                 SC_32x32, BG1_MAP_ADDR);
    setup_hud_palette();
    bgSetEnable(0);
    bgSetDisable(1);
    bgSetEnable(2);
}

static void load_graphics(void) {
    u8 c;

    oamInitGfxSet(&player_pic, (&player_pic_end - &player_pic),
                  &master_pal, (&master_pal_end - &master_pal),
                  MAIN_PAL, SPRITE_TILE_ADDR, OBJ_SIZE16_L32);

    dmaCopyCGram(&flash_pal, 128 + FLASH_PAL * 16, 16);

    dmaCopyCGram(&flash_pal, 128 + BLADE_PAL * 16, 16);
    setPaletteColor(128 + BLADE_PAL * 16 + 1, SNES_RGB(31, 26, 10));
    setPaletteColor(128 + BLADE_PAL * 16 + 2, SNES_RGB(31, 16, 4));

    for (c = 0; c < 16; c++) {
        setPaletteColor(128 + HURT_PAL * 16 + c,
                        (c == 0) ? SNES_RGB(0, 0, 0) : SNES_RGB(31, 4, 4));
    }
}

/* ------------------------------------------------------------------ */
/* Level setup                                                         */
/* ------------------------------------------------------------------ */
static void spawn_enemy(u8 i, s16 x, u8 type) {
    u8 hit_budget;

    if (type == ENEMY_BOSS) {
        enemies[i].hp = (current_level == 1) ? 120 : 180;
    } else {
        hit_budget = (current_level == 1) ? 2 : 3;
        enemies[i].hp = (u8)(PLAYER_DAMAGE * hit_budget);
    }

    enemies[i].type = type;
    enemies[i].x = x;
    enemies[i].y = (type == ENEMY_WRAITH) ? 110 : GROUND_Y;
    enemies[i].base_y = enemies[i].y;
    enemies[i].vx = E_SPD[type] + ((current_level > 1) ? 1 : 0);
    enemies[i].dash = 0;
    enemies[i].max_hp = enemies[i].hp;
    enemies[i].active = 1;
    enemies[i].state = ES_IDLE;
    enemies[i].timer = 0;
    enemies[i].hit_timer = 0;
    enemies[i].dealt = 0;
    enemies[i].facing = 1;
    enemies[i].knock = 0;
}

static void init_level(u8 level) {
    u8 i;

    current_level = level;
    if (level >= 2) weapon_tier = 1;

    setScreenOff();
    load_level_background(level);
    setScreenOn();
    setBrightness(0);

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
    player.dash_timer = 0;
    player.dash_cd = 0;
    player.plunge = 0;
    player.cast_timer = 0;
    player.ember = 50;
    wave_active = 0;
    player.knock = 0;
    player.swing_hits = 0;
    player.anim_frame = PLAYER_FRAME_IDLE;
    player.anim_timer = 0;
    camera_x = 0;

    for (i = 0; i < ENEMY_COUNT; i++) {
        spawn_enemy(i, LV_X[((level - 1) << 3) + i], LV_T[((level - 1) << 3) + i]);
    }

    kills = 0;
    hitstop = 0;
    shake = 0;
    parry_flash = 0;
    hurt_flash = 0;
    last_dmg_taken = 0;
    boss_announced = 0;
    msg_id = 1;
    msg_timer = 110;
    last_hud_state = (GameState)0xFF;
}

/* ------------------------------------------------------------------ */
/* Combat helpers                                                      */
/* ------------------------------------------------------------------ */
static u8 hurt_player(u8 dmg, s16 src_x) {
    s8 dir;

    if (player.invuln_timer > 0) return 3;
    dir = (player.x < src_x) ? -1 : 1;

    if (player.blocking) {
        if (player.guard_timer <= PARRY_WINDOW) {
            player.invuln_timer = 20;
            parry_flash = 6;
            add_ember(20);
            hitstop = 6;
            shake = 3;
            msg_id = 2;
            msg_timer = 40;
            play_sfx(SND_SWORD, 15);
            return 2;
        }
        dmg = (dmg + 3) >> 2;
        player.knock = dir * 3;
        player.invuln_timer = 12;
        hurt_flash = 6;
        last_dmg_taken = dmg;
        play_sfx(SND_HIT, 12);
        if (player.hp > dmg) player.hp -= dmg; else player.hp = 1;
        return 1;
    }

    if (player.hp > dmg) player.hp -= dmg; else player.hp = 0;
    player.invuln_timer = INVULN_FRAMES;
    player.hurt_timer = HURT_FRAMES;
    hurt_flash = 16;
    last_dmg_taken = dmg;
    msg_id = 4;
    msg_timer = 45;
    player.knock = dir * 4;
    player.attacking = 0;
    player.plunge = 0;
    player.vy = -4;
    player.on_ground = 0;
    shake = 8;
    hitstop = 4;
    play_sfx(SND_HIT, 15);
    if (player.hp == 0) {
        current_state = STATE_GAMEOVER;
    }
    return 0;
}

static void kill_enemy(u8 i) {
    enemies[i].active = 0;
    if (kills < 99) kills++;
    add_ember(15);
    if (player.hp + KILL_HEAL < player.max_hp) player.hp += KILL_HEAL;
    else player.hp = player.max_hp;
    if (enemies[i].type == ENEMY_BOSS) {
        weapon_tier = 1;
        current_state = STATE_LEVEL_CLEAR;
    }
}

static void damage_enemy(u8 i, u8 dmg, s8 dir) {
    u8 t;

    t = enemies[i].type;
    if (enemies[i].hp > dmg) enemies[i].hp -= dmg;
    else enemies[i].hp = 0;

    enemies[i].hit_timer = 5;
    hitstop = 4;
    shake = 3;
    add_ember(10);
    play_sfx(SND_HIT, 12);

    if (enemies[i].hp == 0) {
        kill_enemy(i);
        return;
    }

    enemies[i].knock = (t == ENEMY_BOSS) ? 2 : 5;
    if (dir < 0) enemies[i].knock = -enemies[i].knock;

    if (t != ENEMY_BOSS ||
        (enemies[i].state != ES_WINDUP && enemies[i].state != ES_ATTACK)) {
        enemies[i].state = ES_STUN;
        enemies[i].timer = HIT_STUN;
        enemies[i].dealt = 1;
    }
}

static void check_player_attack(void) {
    u8 i, bit, t, dmg;
    s16 ax0, ax1, ay0, ay1, ex0, ex1, ey0, ey1;

    if (player.plunge) {
        dmg = PLUNGE_DAMAGE + (weapon_tier ? 4 : 0);
        if (player.facing) { ax0 = player.x - 10; ax1 = player.x + 22; }
        else               { ax0 = player.x + 10; ax1 = player.x + 42; }
        ay0 = player.y + 10;
        ay1 = player.y + 40;
    } else {
        if (!player.attacking) return;
        if (player.attack_timer > ATTACK_ACTIVE_HI || player.attack_timer < ATTACK_ACTIVE_LO) return;
        dmg = PLAYER_DAMAGE + (weapon_tier ? 3 : 0);
        if (player.facing) { ax0 = player.x - (weapon_tier ? 14 : 8); ax1 = player.x + 14; }
        else               { ax0 = player.x + 18; ax1 = player.x + (weapon_tier ? 46 : 40); }
        ay0 = player.y + 4;
        ay1 = player.y + 27;
    }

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
        damage_enemy(i, dmg, player.facing ? -1 : 1);
        if (current_state == STATE_LEVEL_CLEAR) return;

        if (player.plunge) {
            player.plunge = 0;
            player.vy = -6;
            player.on_ground = 0;
            break;
        }
    }
}

static void update_wave(void) {
    u8 i, t;
    s16 wx0, wx1, wy0, wy1, ex0, ex1, ey0, ey1;

    if (!wave_active) return;

    wave_x += wave_dir * (WAVE_SPEED + (weapon_tier ? 1 : 0));
    wave_dist += WAVE_SPEED;
    if (wave_dist >= WAVE_RANGE + (weapon_tier ? 24 : 0) || wave_x < 0 || wave_x > LEVEL_WIDTH) {
        wave_active = 0;
        return;
    }

    if (wave_dir > 0) { wx0 = wave_x + 12; wx1 = wave_x + 34; }
    else              { wx0 = wave_x - 2;  wx1 = wave_x + 18; }
    wy0 = wave_y + 2;
    wy1 = wave_y + 30;

    for (i = 0; i < ENEMY_COUNT; i++) {
        if (!enemies[i].active) continue;
        t = enemies[i].type;
        ex0 = enemies[i].x + E_L[t];
        ex1 = enemies[i].x + E_R[t];
        ey0 = enemies[i].y + E_T[t];
        ey1 = enemies[i].y + E_B[t];
        if (OVERLAP(wx0, wx1, ex0, ex1) && OVERLAP(wy0, wy1, ey0, ey1)) {
            wave_active = 0;
            damage_enemy(i, WAVE_DAMAGE + (weapon_tier ? 4 : 0), wave_dir);
            return;
        }
    }
}

static void update_player(u16 pad, u16 down) {
    u8 can_act;

    player.vx = 0;
    can_act = (player.hurt_timer == 0 && player.dash_timer == 0 && player.plunge == 0) ? 1 : 0;
    if (player.dash_cd > 0) player.dash_cd--;
    if (player.cast_timer > 0) player.cast_timer--;

    if (down & KEY_R) player.guard_timer = 0;
    else if ((pad & KEY_R) && player.guard_timer < 255) player.guard_timer++;

    player.blocking = (can_act && (pad & KEY_R) && !player.attacking && player.on_ground) ? 1 : 0;

    if (can_act && !player.blocking) {
        if (pad & KEY_LEFT)  { player.vx = -PLAYER_SPEED; player.facing = 1; }
        if (pad & KEY_RIGHT) { player.vx =  PLAYER_SPEED; player.facing = 0; }

        if ((down & KEY_A) && player.on_ground && player.dash_cd == 0) {
            if (pad & KEY_LEFT)  player.facing = 1;
            if (pad & KEY_RIGHT) player.facing = 0;
            player.dash_timer = DASH_FRAMES;
            player.dash_cd = DASH_COOLDOWN;
            player.attacking = 0;
            if (player.invuln_timer < DASH_FRAMES + 2) player.invuln_timer = DASH_FRAMES + 2;
        }

        if ((down & KEY_B) && player.on_ground) {
            player.vy = JUMP_SPEED;
            player.on_ground = 0;
        }

        if ((down & KEY_Y) && !player.attacking) {
            player.swing_hits = 0;
            play_sfx(SND_SWORD, 12);
            if (player.on_ground) {
                player.attacking = 1;
                player.attack_timer = ATTACK_FRAMES;
            } else {
                player.plunge = 1;
            }
        }

        if ((down & KEY_X) && player.ember >= WAVE_COST && !wave_active && !player.attacking) {
            player.ember -= WAVE_COST;
            wave_active = 1;
            wave_dist = 0;
            wave_dir = player.facing ? -1 : 1;
            wave_x = player.facing ? (player.x - 12) : (player.x + 12);
            wave_y = player.y;
            player.cast_timer = 8;
            play_sfx(SND_SWORD, 15);
        }
    }

    if (player.dash_timer > 0) {
        player.dash_timer--;
        player.vx = player.facing ? -DASH_SPEED : DASH_SPEED;
    }
    if (player.plunge) {
        player.vx = player.facing ? -3 : 3;
        player.vy = 6;
    }
    if (!(pad & KEY_B) && player.vy < JUMP_CUT) player.vy = JUMP_CUT;
    if (player.attacking && --player.attack_timer == 0) player.attacking = 0;
    if (player.hurt_timer > 0) player.hurt_timer--;

    if (player.knock != 0) {
        player.x += player.knock;
        if (frame_ctr & 1) player.knock += (player.knock > 0) ? -1 : 1;
    }

    player.x += player.vx;
    player.vy += 1;
    player.y += player.vy;

    if (player.y >= GROUND_Y) {
        player.y = GROUND_Y;
        player.vy = 0;
        player.on_ground = 1;
        if (player.plunge) {
            player.plunge = 0;
            shake = 5;
            play_sfx(SND_HIT, 10);
        }
    }

    if (player.x < 8)                player.x = 8;
    if (player.x > LEVEL_WIDTH - 64) player.x = LEVEL_WIDTH - 64;

    camera_x = player.x - 112;
    if (camera_x < 0)          camera_x = 0;
    if (camera_x > CAMERA_MAX) camera_x = CAMERA_MAX;

    if (player.invuln_timer > 0) player.invuln_timer--;

    if (player.dash_timer > 0 || player.plunge || player.cast_timer > 0) {
        player.anim_frame = PLAYER_FRAME_STRIKE;
    } else if (player.attacking) {
        if (player.attack_timer > ATTACK_ACTIVE_HI)       player.anim_frame = PLAYER_FRAME_WIND;
        else if (player.attack_timer >= ATTACK_ACTIVE_LO) player.anim_frame = PLAYER_FRAME_STRIKE;
        else                                              player.anim_frame = PLAYER_FRAME_IDLE;
        player.anim_timer = 0;
    } else if (player.blocking) {
        player.anim_frame = PLAYER_FRAME_GUARD;
    } else if (!player.on_ground) {
        player.anim_frame = PLAYER_FRAME_JUMP;
    } else if (player.vx != 0) {
        if (++player.anim_timer >= 8) {
            player.anim_timer = 0;
            player.anim_frame = (player.anim_frame == PLAYER_FRAME_WALK1)
                              ? PLAYER_FRAME_WALK2 : PLAYER_FRAME_WALK1;
        }
        if (player.anim_frame != PLAYER_FRAME_WALK1 && player.anim_frame != PLAYER_FRAME_WALK2)
            player.anim_frame = PLAYER_FRAME_WALK1;
    } else {
        player.anim_frame = PLAYER_FRAME_IDLE;
        player.anim_timer = 0;
    }
}

static void enemy_attack_hit(u8 i) {
    Enemy *e = &enemies[i];
    s16 ax0, ax1, ay0, ay1, px0, px1, py0, py1;
    u8 dmg, r;

    if (e->dealt) return;
    if (e->type == ENEMY_SOLDIER) {
        if (e->facing) { ax0 = e->x - 12; ax1 = e->x + 12; }
        else           { ax0 = e->x + 20; ax1 = e->x + 44; }
        ay0 = e->y + 10; ay1 = e->y + 24;
    } else if (e->type == ENEMY_BOSS && e->dash == 0) {
        ax0 = e->x - 14; ax1 = e->x + 46;
        ay0 = e->y + 14; ay1 = e->y + 34;
    } else {
        ax0 = e->x + 2;  ax1 = e->x + 30;
        ay0 = e->y + E_T[e->type]; ay1 = e->y + 31;
    }

    px0 = player.x + 10; px1 = player.x + 22;
    py0 = player.y + 8;  py1 = player.y + 31;
    if (!(OVERLAP(ax0, ax1, px0, px1) && OVERLAP(ay0, ay1, py0, py1))) return;

    dmg = E_DMG[e->type];
    if (e->type == ENEMY_BOSS && e->dash == 0) dmg = 22;
    if (current_level > 1) dmg += 4;

    r = hurt_player(dmg, e->x + 16);
    if (r == 3) return;
    e->dealt = 1;
    if (r == 2) {
        e->state = ES_STUN;
        e->timer = (e->type == ENEMY_BOSS) ? 30 : PARRY_STUN;
        e->hit_timer = 6;
        e->knock = e->facing ? 4 : -4;
    } else if (r == 1) {
        e->knock = e->facing ? 3 : -3;
    }
}

static void update_enemy(u8 i) {
    Enemy *e = &enemies[i];
    s16 dx, adx, ty;
    u8 rage;

    if (!e->active) return;
    if (e->hit_timer > 0) e->hit_timer--;

    dx = player.x - e->x;
    adx = iabs16(dx);
    rage = (e->type == ENEMY_BOSS && e->hp <= (e->max_hp >> 1)) ? 1 : 0;

    if (e->knock != 0) {
        e->x += e->knock;
        if (frame_ctr & 1) e->knock += (e->knock > 0) ? -1 : 1;
    }

    if (e->type == ENEMY_WRAITH && e->state != ES_ATTACK) {
        ty = e->base_y + BOB[(frame_ctr >> 3) & 7];
        if (e->y < ty) e->y++;
        else if (e->y > ty) e->y--;
    }

    if (e->state == ES_IDLE) {
        if ((e->type == ENEMY_BOSS && player.x > BOSS_ARENA_X) || adx < CHASE_RANGE)
            e->state = ES_CHASE;
    } else if (e->state == ES_CHASE) {
        e->facing = (dx < 0) ? 1 : 0;
        if (adx > 18) e->x += (dx < 0) ? -(e->vx + rage) : (e->vx + rage);
        if (e->type == ENEMY_SOLDIER && adx < 40)        { e->state = ES_WINDUP; e->timer = 22; }
        else if (e->type == ENEMY_HOUND && adx < 110)    { e->state = ES_WINDUP; e->timer = 16; }
        else if (e->type == ENEMY_WRAITH && adx < 100)   { e->state = ES_WINDUP; e->timer = 20; }
        else if (e->type == ENEMY_BOSS && (adx < 64 || (rage && adx < 160))) {
            e->state = ES_WINDUP; e->timer = rage ? 18 : 26;
        }
    } else if (e->state == ES_WINDUP) {
        if (--e->timer == 0) {
            e->state = ES_ATTACK; e->dealt = 0; e->dash = 0;
            if (e->type == ENEMY_SOLDIER)     e->timer = 10;
            else if (e->type == ENEMY_HOUND)  { e->timer = 16; e->dash = e->facing ? -4 : 4; }
            else if (e->type == ENEMY_WRAITH) { e->timer = 22; e->dash = e->facing ? -3 : 3; }
            else if (adx < 64)                e->timer = 10;
            else                              { e->timer = 20; e->dash = e->facing ? -4 : 4; }
        }
    } else if (e->state == ES_ATTACK) {
        e->x += e->dash;
        if (e->type == ENEMY_WRAITH && e->y < player.y) e->y += 3;
        enemy_attack_hit(i);
        if (--e->timer == 0) {
            e->state = ES_RECOVER;
            if (e->type == ENEMY_SOLDIER)      e->timer = 30;
            else if (e->type == ENEMY_HOUND)   e->timer = 40;
            else if (e->type == ENEMY_WRAITH)  e->timer = 36;
            else                               e->timer = rage ? 24 : 40;
            e->dash = 0;
        }
    } else if (--e->timer == 0) {
        e->state = ES_CHASE;
    }

    if (e->x < 8) e->x = 8;
    if (e->x > LEVEL_WIDTH - 40) e->x = LEVEL_WIDTH - 40;
}

static void draw_sprites(void) {
    u8 i, id, row, pal, blade_pal, hide_player;
    s16 sx, fx;

    blade_pal = weapon_tier ? BLADE_PAL : MAIN_PAL;
    hide_player = (player.invuln_timer > 0 && hurt_flash == 0 && parry_flash == 0 &&
                   player.blocking == 0 && player.dash_timer == 0 &&
                   (player.invuln_timer & 2) != 0) ? 1 : 0;

    sx = player.x - camera_x;
    if (hide_player) {
        oamSetEx(0, OBJ_LARGE, OBJ_HIDE);
    } else {
        pal = hurt_flash ? HURT_PAL : (parry_flash ? FLASH_PAL : MAIN_PAL);
        oamSet(0, sx, player.y, 3, player.facing, 0, FRAME_TILE(player.anim_frame), pal);
        oamSetEx(0, OBJ_LARGE, OBJ_SHOW);
    }

    if (player.attacking && player.attack_timer <= ATTACK_ACTIVE_HI &&
        player.attack_timer >= ATTACK_ACTIVE_LO) {
        fx = player.facing ? (sx - (weapon_tier ? 16 : 12)) : (sx + (weapon_tier ? 16 : 12));
        oamSet(SLASH_OAM, fx, player.y, 3, player.facing, 0, FRAME_TILE(PLAYER_FRAME_FX), blade_pal);
        oamSetEx(SLASH_OAM, OBJ_LARGE, OBJ_SHOW);
    } else {
        oamSetEx(SLASH_OAM, OBJ_LARGE, OBJ_HIDE);
    }

    if (wave_active) {
        fx = wave_x - camera_x;
        if (fx < -32 || fx > SCREEN_WIDTH) {
            oamSetEx(WAVE_OAM, OBJ_LARGE, OBJ_HIDE);
        } else {
            oamSet(WAVE_OAM, fx, wave_y, 3, (wave_dir < 0) ? 1 : 0, 0,
                   FRAME_TILE(PLAYER_FRAME_FX), blade_pal);
            oamSetEx(WAVE_OAM, OBJ_LARGE, OBJ_SHOW);
        }
    } else {
        oamSetEx(WAVE_OAM, OBJ_LARGE, OBJ_HIDE);
    }

    for (i = 0; i < ENEMY_COUNT; i++) {
        id = ENEMY_OAM(i);
        sx = enemies[i].x - camera_x;
        if (!enemies[i].active || sx < -32 || sx > SCREEN_WIDTH) {
            oamSetEx(id, OBJ_LARGE, OBJ_HIDE);
        } else {
            row = (enemies[i].state == ES_WINDUP || enemies[i].state == ES_ATTACK)
                ? 1 : (u8)((frame_ctr >> 4) & 1);
            pal = (enemies[i].hit_timer > 0 ||
                   (enemies[i].state == ES_WINDUP && (enemies[i].timer & 2)))
                ? FLASH_PAL : MAIN_PAL;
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
    oamSetEx(WAVE_OAM, OBJ_LARGE, OBJ_HIDE);
    for (i = 0; i < ENEMY_COUNT; i++) oamSetEx(ENEMY_OAM(i), OBJ_LARGE, OBJ_HIDE);
}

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
    u8 k, filled;
    filled = (u8)((((u16)val * cells) + maxv - 1) / maxv);
    for (k = 0; k < cells; k++) buf[k] = (k < filled) ? '=' : '.';
    buf[cells] = '\0';
    consoleDrawText(x, y, buf);
}

static void clear_text(void) {
    static const u8 rows[12] = { 1, 2, 3, 4, 5, 12, 13, 14, 15, 24, 25, 26 };
    u8 k;
    for (k = 0; k < 12; k++) consoleDrawText(0, rows[k], "                                ");
}

static void update_hud(void) {
    u8 boss_hp = enemies[BOSS_INDEX].active ? enemies[BOSS_INDEX].hp : 0;
    u8 boss_vis = (enemies[BOSS_INDEX].active && player.x > BOSS_ARENA_X) ? 1 : 0;
    u8 shown_msg = (msg_timer > 0) ? msg_id : 0;
    u8 hurt_vis = (hurt_flash > 0) ? 1 : 0;

    if (current_state == last_hud_state && player.hp == last_hud_hp &&
        boss_hp == last_hud_boss_hp && player.blocking == last_hud_guard &&
        boss_vis == last_hud_boss_vis && kills == last_hud_kills &&
        player.ember == last_hud_ember && shown_msg == last_hud_msg &&
        hurt_vis == last_hud_hurt) {
        return;
    }

    clear_text();

    if (current_state == STATE_TITLE) {
        consoleDrawText(8, 3, "THE SILENT SWORD");
        consoleDrawText(4, 5, "- DARK FANTASY ACTION -");
        consoleDrawText(1, 26, "B:JMP Y:CUT R:GRD A:DSH X:WAVE");
        consoleDrawText(8, 24, "AIR + Y = DIVE STRIKE");
        title_blink = 0xFF;
    } else if (current_state == STATE_PLAYING || current_state == STATE_PAUSED) {
        consoleDrawText(1, 1, "HP");
        draw_bar(4, 1, player.hp, player.max_hp, 10);
        if (hurt_vis)               consoleDrawText(15, 1, "HURT!");
        else if (player.blocking) consoleDrawText(15, 1, "GUARD");
        consoleDrawText(21, 1, "KILLS");
        draw_num3(27, 1, kills);
        consoleDrawText(1, 2, "EMBR");
        draw_bar(6, 2, player.ember, 100, 10);
        if (weapon_tier) consoleDrawText(18, 2, "BLADE+2");
        else if (player.ember >= WAVE_COST) consoleDrawText(18, 2, "X READY");
        if (boss_vis) {
            if (current_level == 1) {
                consoleDrawText(1, 3, "GATEKEEPER");
                draw_bar(12, 3, boss_hp, enemies[BOSS_INDEX].max_hp, 12);
            } else {
                consoleDrawText(1, 3, "HOLLOW KING");
                draw_bar(13, 3, boss_hp, enemies[BOSS_INDEX].max_hp, 12);
            }
        }
        if (shown_msg == 4) {
            consoleDrawText(10, 4, "TOOK -");
            draw_num3(15, 4, last_dmg_taken);
            consoleDrawText(19, 4, "DMG!");
        } else if (shown_msg == 1) {
            consoleDrawText(current_level == 1 ? 7 : 9, 4,
                            current_level == 1 ? "THE FORGOTTEN PASS" : "THE ASHEN KEEP");
        } else if (shown_msg == 2) {
            consoleDrawText(12, 4, "PARRY!");
        } else if (shown_msg == 3) {
            consoleDrawText(5, 4,
                            current_level == 1 ? "THE GATEKEEPER AWAKENS" : "THE HOLLOW KING RISES");
        }
        if (current_state == STATE_PAUSED) consoleDrawText(13, 13, "PAUSED");
    } else if (current_state == STATE_GAMEOVER) {
        consoleDrawText(8, 12, "YOU HAVE FALLEN");
        consoleDrawText(6, 14, "PRESS START TO RETRY");
    } else if (current_state == STATE_LEVEL_CLEAR) {
        if (current_level == 1) {
            consoleDrawText(6, 12, "THE GATEKEEPER FALLS");
            consoleDrawText(10, 13, "STAGE CLEAR");
            consoleDrawText(4, 15, "PRESS START FOR STAGE 2");
        } else {
            consoleDrawText(5, 12, "THE HOLLOW KING FALLS");
            consoleDrawText(3, 13, "THE SILENT SWORD PREVAILS");
            consoleDrawText(10, 15, "PRESS START");
        }
    }

    last_hud_state = current_state;
    last_hud_hp = player.hp;
    last_hud_boss_hp = boss_hp;
    last_hud_guard = player.blocking;
    last_hud_boss_vis = boss_vis;
    last_hud_kills = kills;
    last_hud_ember = player.ember;
    last_hud_msg = shown_msg;
    last_hud_hurt = hurt_vis;
}

static void update_title_blink(void) {
    u8 on = (u8)((frame_ctr >> 5) & 1);
    if (on == title_blink) return;
    title_blink = on;
    consoleDrawText(10, 25, on ? "PRESS START" : "           ");
}

static void fade_out(void) {
    u8 b;
    for (b = 15; b > 0; b--) {
        setBrightness(b);
        spcProcess();
        WaitForVBlank();
        oamUpdate();
        WaitForVBlank();
    }
    setBrightness(0);
}

static void fade_in(void) {
    u8 b;
    for (b = 1; b <= 15; b++) {
        setBrightness(b);
        spcProcess();
        WaitForVBlank();
        oamUpdate();
        WaitForVBlank();
    }
}

static void go_title(void) {
    fade_out();
    hide_sprites();
    setScreenOff();
    load_title_background();
    setScreenOn();
    setBrightness(0);
    camera_x = 0;
    bgSetScroll(0, 0, 0);
    bgSetScroll(1, 0, 0);
    bgSetScroll(2, 0, 0);
    msg_timer = 0;
    hurt_flash = 0;
    current_state = STATE_TITLE;
    last_hud_state = (GameState)0xFF;
    update_hud();
    fade_in();
}

static void start_level(u8 level) {
    fade_out();
    hide_sprites();
    init_level(level);
    current_state = STATE_PLAYING;
    bgSetScroll(0, 0, 0);
    bgSetScroll(1, 0, 0);
    bgSetScroll(2, 0, 0);
    draw_sprites();
    update_hud();
    fade_in();
}

void main(void) {
    u16 pad, down;
    u8 i;

    spcBoot();
    spcSetBank(&SOUNDBANK__);
    spcAllocateSoundRegion(12);

    consoleInit();
    consoleSetTextMapPtr(HUD_MAP_ADDR);
    consoleSetTextGfxPtr(HUD_TILE_ADDR);
    consoleInitDefaultText(0);
    setup_hud_palette();

    spcSetSoundEntry(15, 8, 4, (&sfx_hit_brr_end - &sfx_hit_brr), &sfx_hit_brr, &hit_sound);
    spcSetSoundEntry(12, 8, 4, (&sfx_sword_brr_end - &sfx_sword_brr), &sfx_sword_brr, &sword_sound);

    spcStop();
    spcLoad(0);
    spcSetModuleVolume(127);
    spcPlay(0);
    spcProcess();

    load_graphics();
    hide_sprites();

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
    weapon_tier = 0;
    current_state = STATE_TITLE;
    title_blink = 0xFF;
    update_hud();

    while (1) {
        pad  = padsCurrent(0);
        down = padsDown(0);
        frame_ctr++;

        if (msg_timer > 0) msg_timer--;
        if (parry_flash > 0) parry_flash--;
        if (hurt_flash > 0) hurt_flash--;

        if (current_state == STATE_TITLE) {
            update_title_blink();
            if (down & (KEY_START | KEY_A)) start_level(1);
        } else if (current_state == STATE_PLAYING) {
            if (down & KEY_START) {
                current_state = STATE_PAUSED;
            } else if (hitstop > 0) {
                hitstop--;
            } else {
                update_player(pad, down);
                check_player_attack();
                update_wave();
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
            if (down & KEY_START) current_state = STATE_PLAYING;
        } else if (current_state == STATE_GAMEOVER) {
            if (down & KEY_START) start_level(current_level);
        } else {
            if (down & KEY_START) {
                if (current_level == 1) start_level(2);
                else go_title();
            }
        }

        update_hud();
        spcProcess();
        WaitForVBlank();
        oamUpdate();
    }
}