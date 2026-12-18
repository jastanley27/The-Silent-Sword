/*
 * THE SILENT SWORD - Level 1: THE FORGOTTEN PASS
 * Background + animated player/sword + enemy sprites + BG3 HUD
 */
#include <snes.h>
#include "game.h"

/* Graphics exported from data.asm */
extern char forgotten_pass_pic, forgotten_pass_pic_end;
extern char forgotten_pass_map, forgotten_pass_map_end;
extern char forgotten_pass_pal, forgotten_pass_pal_end;
extern char title_bg_pic, title_bg_pic_end;
extern char title_bg_map, title_bg_map_end;
extern char title_bg_pal, title_bg_pal_end;

extern char player_pic, player_pic_end;
extern char player_pal, player_pal_end;

extern char enemies_pic, enemies_pic_end;
extern char enemies_pal, enemies_pal_end;

extern char sfx_sword_brr, sfx_sword_brr_end;
extern char sfx_hit_brr, sfx_hit_brr_end;
extern char theme_brr, theme_brr_end;

GameState current_state = STATE_TITLE;
Player player;
Enemy enemies[ENEMY_COUNT];
s16 camera_x = 0;

/* VRAM word addresses (Mode 1) */
#define BG1_TILE_ADDR     0x0000
#define SPRITE_TILE_ADDR  0x4000
#define BG1_MAP_ADDR      0x6800
#define HUD_MAP_ADDR      0x6C00
#define HUD_TILE_ADDR     0x5000

/* Sprites are 32x32 frames in a 4-frame row: frame n starts at tile n*4. */
#define FRAME_TILES  4

/* Sprite palette slots: player = 0 (CGRAM 128), enemies = 1 (CGRAM 144) */
#define PLAYER_PAL 0
#define ENEMY_PAL  1

/* OAM ids: player = 0, sword = 4, enemy i = 8 + i*4 */
#define SWORD_OAM       4
#define ENEMY_OAM(i)    (8 + ((i) << 2))

static u16 enemy_tile_base;
static u16 sword_tile_base;
static GameState last_hud_state = (GameState)0xFF;
static u8 last_hud_hp = 0xFF;
static u8 last_hud_boss_hp = 0xFF;
static u8 last_hud_guard = 0xFF;
static u8 last_hud_boss_vis = 0xFF;
static brrsamples sword_sound;
static brrsamples hit_sound;
static brrsamples theme_sound;

static void load_level_background(void) {
    bgInitTileSet(0, &forgotten_pass_pic, &forgotten_pass_pal, 0,
                  (&forgotten_pass_pic_end - &forgotten_pass_pic),
                  (&forgotten_pass_pal_end - &forgotten_pass_pal),
                  BG_16COLORS, BG1_TILE_ADDR);

    bgInitMapSet(0, &forgotten_pass_map,
                 (&forgotten_pass_map_end - &forgotten_pass_map),
                 SC_32x32, BG1_MAP_ADDR);
}

static void load_title_background(void) {
    bgInitTileSet(0, &title_bg_pic, &title_bg_pal, 1,
                  (&title_bg_pic_end - &title_bg_pic),
                  (&title_bg_pal_end - &title_bg_pal),
                  BG_16COLORS, BG1_TILE_ADDR);

    bgInitMapSet(0, &title_bg_map,
                 (&title_bg_map_end - &title_bg_map),
                 SC_32x32, BG1_MAP_ADDR);
}

static void spawn_enemy(u8 i, s16 x, s16 y, u8 type, u8 hp, s16 speed) {
    enemies[i].x = x;
    enemies[i].y = y;
    enemies[i].vx = speed;
    enemies[i].type = type;
    enemies[i].hp = hp;
    enemies[i].active = 1;
    enemies[i].hit_timer = 0;
    enemies[i].facing = 1;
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
    player.invuln_timer = 0;
    player.anim_frame = PLAYER_FRAME_IDLE;
    player.anim_timer = 0;
    camera_x = 0;

    for (i = 0; i < ENEMY_COUNT; i++) {
        enemies[i].active = 0;
    }

    spawn_enemy(0, 180, GROUND_Y, ENEMY_SOLDIER, 30,  1);
    spawn_enemy(1, 320, 130,      ENEMY_WRAITH,  25,  2);
    spawn_enemy(2, 460, GROUND_Y, ENEMY_HOUND,   20,  2);
    spawn_enemy(3, 640, GROUND_Y, ENEMY_SOLDIER, 30,  1);
    spawn_enemy(4, 820, GROUND_Y, ENEMY_BOSS,   120,  2);

    last_hud_state = (GameState)0xFF;
}

static void load_graphics(void) {
    u16 player_tiles;

    /* Player tiles + palette -> sprite palette 0 */
    oamInitGfxSet(&player_pic, (&player_pic_end - &player_pic),
                  &player_pal, (&player_pal_end - &player_pal),
                  PLAYER_PAL, SPRITE_TILE_ADDR, OBJ_SIZE16_L32);

    /* Reuse slash frame tiles for the swinging sword overlay if sheet has 4 frames */
    player_tiles = ((u16)(&player_pic_end - &player_pic)) >> 5;
    sword_tile_base = (player_tiles >= 16) ? (PLAYER_FRAME_SLASH * FRAME_TILES) : 0;

    /* Enemy tiles after player tiles, aligned to 16-tile row */
    enemy_tile_base = (player_tiles + 15) & 0xFFF0;
    dmaCopyVram(&enemies_pic, SPRITE_TILE_ADDR + enemy_tile_base * 16,
                (&enemies_pic_end - &enemies_pic));

    /* Enemy palette -> sprite palette 1 (CGRAM 128 + 16) */
    dmaCopyCGram(&enemies_pal, 128 + ENEMY_PAL * 16,
                 (&enemies_pal_end - &enemies_pal));
}

static void update_player(u16 pad, u16 down) {
    player.vx = 0;
    player.blocking = (pad & KEY_R) ? 1 : 0;

    if (!player.blocking) {
        if (pad & KEY_LEFT)  { player.vx = -PLAYER_SPEED; player.facing = 1; }
        if (pad & KEY_RIGHT) { player.vx =  PLAYER_SPEED; player.facing = 0; }
    }

    if ((down & KEY_B) && player.on_ground) {
        player.vy = JUMP_SPEED;
        player.on_ground = 0;
    }

    if ((down & KEY_Y) && !player.attacking && !player.blocking) {
        player.attacking = 1;
        player.attack_timer = ATTACK_FRAMES;
        spcPlaySoundV(0, 12);
    }

    if (player.attacking) {
        player.attack_timer--;
        if (player.attack_timer == 0) player.attacking = 0;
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
        player.anim_frame = PLAYER_FRAME_SLASH;
        player.anim_timer = 0;
    } else if (player.vx != 0 && player.on_ground) {
        player.anim_timer++;
        if (player.anim_timer >= 8) {
            player.anim_timer = 0;
            player.anim_frame = (player.anim_frame == PLAYER_FRAME_WALK1)
                              ? PLAYER_FRAME_WALK2
                              : PLAYER_FRAME_WALK1;
        }
    } else {
        player.anim_frame = PLAYER_FRAME_IDLE;
        player.anim_timer = 0;
    }
}

static void update_enemies(void) {
    u8 i;
    s16 dist;

    for (i = 0; i < ENEMY_COUNT; i++) {
        if (!enemies[i].active) continue;
        if (enemies[i].hit_timer > 0) enemies[i].hit_timer--;

        dist = player.x - enemies[i].x;
        if (dist > 0 && dist < CHASE_RANGE && enemies[i].hit_timer == 0) {
            enemies[i].x += enemies[i].vx;
            enemies[i].facing = 0;
        } else if (dist < 0 && dist > -CHASE_RANGE && enemies[i].hit_timer == 0) {
            enemies[i].x -= enemies[i].vx;
            enemies[i].facing = 1;
        }

        if (enemies[i].x < 8) enemies[i].x = 8;
        if (enemies[i].x > LEVEL_WIDTH - 32) enemies[i].x = LEVEL_WIDTH - 32;
    }
}

static void check_combat_collisions(void) {
    u8 i;
    s16 hx;
    u8 dmg;

    for (i = 0; i < ENEMY_COUNT; i++) {
        if (!enemies[i].active) continue;

        /* Player sword hits enemy */
        if (player.attacking && enemies[i].hit_timer == 0) {
            hx = player.facing ? (player.x - 28) : (player.x + 12);

            if (enemies[i].x >= hx && enemies[i].x <= hx + 28 &&
                enemies[i].y >= player.y - 24 && enemies[i].y <= player.y + 16) {

                if (enemies[i].hp > PLAYER_DAMAGE) enemies[i].hp -= PLAYER_DAMAGE;
                else enemies[i].hp = 0;

                enemies[i].hit_timer = HIT_STUN;
                enemies[i].x += player.facing ? -10 : 10;
                spcPlaySoundV(1, 15);

                if (enemies[i].hp == 0) {
                    enemies[i].active = 0;
                    if (enemies[i].type == ENEMY_BOSS) {
                        current_state = STATE_LEVEL_CLEAR;
                        return;
                    }
                }
            }
        }

        /* Enemy touches player */
        if (enemies[i].active && player.invuln_timer == 0 &&
            player.x >= enemies[i].x - 14 && player.x <= enemies[i].x + 14 &&
            player.y >= enemies[i].y - 20 && player.y <= enemies[i].y + 20) {

            dmg = (enemies[i].type == ENEMY_BOSS) ? 20 : 10;
            if (player.blocking) dmg >>= 1;
            if (player.hp > dmg) player.hp -= dmg;
            else player.hp = 0;

            player.invuln_timer = INVULN_FRAMES;
            if (player.hp == 0) {
                current_state = STATE_GAMEOVER;
                return;
            }
        }
    }
}

static void draw_sprites(void) {
    u8 i;
    u8 id;
    s16 sx;
    s16 slash_x;
    u8 hide_player;
    u8 flip_y;

    /* Blink during invulnerability frames */
    hide_player = (player.invuln_timer > 0) && ((player.invuln_timer & 2) != 0);

    sx = player.x - camera_x;
    if (hide_player) {
        oamSetEx(0, OBJ_LARGE, OBJ_HIDE);
    } else {
        oamSet(0, sx, player.y, 3, player.facing, 0,
               player.anim_frame * FRAME_TILES, PLAYER_PAL);
        oamSetEx(0, OBJ_LARGE, OBJ_SHOW);
    }

    /* Swinging sword arc sprite during active attack frames */
    if (player.attacking && player.attack_timer > 2) {
        slash_x = player.facing ? (sx - 20) : (sx + 20);
        flip_y = (player.attack_timer < (ATTACK_FRAMES >> 1)) ? 1 : 0;
        oamSet(SWORD_OAM, slash_x, player.y, 3, player.facing, flip_y,
               sword_tile_base, PLAYER_PAL);
        oamSetEx(SWORD_OAM, OBJ_LARGE, OBJ_SHOW);
    } else {
        oamSetEx(SWORD_OAM, OBJ_LARGE, OBJ_HIDE);
    }

    /* Enemies: 32x32, flipped toward player */
    for (i = 0; i < ENEMY_COUNT; i++) {
        id = ENEMY_OAM(i);
        sx = enemies[i].x - camera_x;

        if (!enemies[i].active || sx < -32 || sx > SCREEN_WIDTH) {
            oamSetEx(id, OBJ_LARGE, OBJ_HIDE);
        } else {
            oamSet(id, sx, enemies[i].y, 2, enemies[i].facing, 0,
                   enemy_tile_base + enemies[i].type * FRAME_TILES,
                   ENEMY_PAL);
            oamSetEx(id, OBJ_LARGE, OBJ_SHOW);
        }
    }
}

static void hide_sprites(void) {
    u8 i;

    oamSetEx(0, OBJ_LARGE, OBJ_HIDE);
    oamSetEx(SWORD_OAM, OBJ_LARGE, OBJ_HIDE);
    for (i = 0; i < ENEMY_COUNT; i++) {
        oamSetEx(ENEMY_OAM(i), OBJ_LARGE, OBJ_HIDE);
    }
}

static void draw_num3(u16 x, u16 y, u8 val) {
    char buf[4];
    buf[0] = (val >= 100) ? ('0' + (val / 100)) : ' ';
    buf[1] = (val >= 10)  ? ('0' + ((val / 10) % 10)) : ' ';
    buf[2] = '0' + (val % 10);
    buf[3] = '\0';
    consoleDrawText(x, y, buf);
}

static void update_hud(void) {
    u8 boss_hp = enemies[4].active ? enemies[4].hp : 0;
    u8 boss_vis = (enemies[4].active && (player.x > 640)) ? 1 : 0;

    if (current_state == last_hud_state &&
        player.hp == last_hud_hp &&
        boss_hp == last_hud_boss_hp &&
        player.blocking == last_hud_guard &&
        boss_vis == last_hud_boss_vis) {
        return;
    }

    consoleDrawText(0, 0, "                                ");
    consoleDrawText(0, 1, "                                ");
    consoleDrawText(0, 13, "                                ");
    consoleDrawText(0, 15, "                                ");

    if (current_state == STATE_TITLE) {
        consoleDrawText(7, 13, "THE SILENT SWORD");
        consoleDrawText(6, 15, "PRESS START TO BEGIN");
    } else if (current_state == STATE_PLAYING || current_state == STATE_PAUSED) {
        consoleDrawText(1, 0, "HP:");
        draw_num3(4, 0, player.hp);
        consoleDrawText(9, 0, player.blocking ? "GUARD" : "     ");
        if (boss_vis) {
            consoleDrawText(17, 0, "BOSS:");
            draw_num3(22, 0, boss_hp);
        }
        if (current_state == STATE_PAUSED) {
            consoleDrawText(12, 13, "PAUSED");
        }
    } else if (current_state == STATE_GAMEOVER) {
        consoleDrawText(11, 13, "GAME OVER");
        consoleDrawText(6, 15, "PRESS START FOR TITLE");
    } else if (current_state == STATE_LEVEL_CLEAR) {
        consoleDrawText(10, 13, "STAGE CLEAR");
        consoleDrawText(6, 15, "PRESS START FOR TITLE");
    }

    last_hud_state = current_state;
    last_hud_hp = player.hp;
    last_hud_boss_hp = boss_hp;
    last_hud_guard = player.blocking;
    last_hud_boss_vis = boss_vis;
}

static void go_title(void) {
    hide_sprites();
    setScreenOff();
    load_title_background();
    setScreenOn();
    camera_x = 0;
    bgSetScroll(0, 0, 0);
    current_state = STATE_TITLE;
    last_hud_state = (GameState)0xFF;
}

void main(void) {
    u16 pad;
    u16 down;

    spcBoot();
    spcAllocateSoundRegion(160);

    consoleInit();
    consoleSetTextMapPtr(HUD_MAP_ADDR);
    consoleSetTextGfxPtr(HUD_TILE_ADDR);
    consoleInitDefaultText(0);

    spcSetSoundEntry(5, 8, 3,
                     (&theme_brr_end - &theme_brr),
                     &theme_brr, &theme_sound);
    spcSetSoundEntry(12, 8, 4,
                     (&sfx_sword_brr_end - &sfx_sword_brr),
                     &sfx_sword_brr, &sword_sound);
    spcSetSoundEntry(15, 8, 4,
                     (&sfx_hit_brr_end - &sfx_hit_brr),
                     &sfx_hit_brr, &hit_sound);

    load_graphics();
    hide_sprites();

    /* Mode 1: BG1 = level, BG2 = disabled, BG3 = HUD text */
    setMode(BG_MODE1, 0);
    bgSetDisable(1);
    bgSetEnable(2);

    /* Ensure BG3 (text layer) sits above BG1 and sprites */
    bgSetMapPtr(2, HUD_MAP_ADDR, SC_32x32);
    bgSetScroll(2, 0, 0);
    bgSetScroll(0, 0, 0);
    load_title_background();
    setScreenOn();

    current_state = STATE_TITLE;
    spcPlaySound(2);
    update_hud();

    while (1) {
        pad  = padsCurrent(0);
        down = padsDown(0);

        if (current_state == STATE_TITLE) {
            if (down & (KEY_START | KEY_A)) {
                init_level_1();
                current_state = STATE_PLAYING;
            }
        } else if (current_state == STATE_PLAYING) {
            if (down & KEY_START) {
                current_state = STATE_PAUSED;
            } else {
                update_player(pad, down);
                update_enemies();
                check_combat_collisions();
                bgSetScroll(0, camera_x, 0);
                draw_sprites();
            }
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