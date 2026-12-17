/*
 * THE SILENT SWORD - Level 1: THE FORGOTTEN PASS
 * Background + player sprite version
 */
#include <snes.h>
#include "game.h"

/* Graphics exported from data.asm */
extern char forgotten_pass_pic, forgotten_pass_pic_end;
extern char forgotten_pass_map, forgotten_pass_map_end;
extern char forgotten_pass_pal, forgotten_pass_pal_end;

extern char player_pic, player_pic_end;
extern char player_pal, player_pal_end;

extern char enemies_pic, enemies_pic_end;
extern char enemies_pal, enemies_pal_end;

GameState current_state = STATE_TITLE;
Player player;
Enemy enemies[8];
s16 camera_x = 0;
u8 bgm_volume = 100;
u8 menu_cursor = 0;

/* VRAM layout (common Mode 1 arrangement) */
#define BG1_TILE_ADDR   0x0000
#define BG1_MAP_ADDR    0x1000
#define SPRITE_TILE_ADDR 0x2000

void init_level_1(void) {
    u8 i;

    player.x = 32;
    player.y = 160;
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
    player.anim_frame = 0;
    camera_x = 0;

    /* Level 1 enemies */
    enemies[0].x = 180;  enemies[0].y = 160; enemies[0].vx = -1;
    enemies[0].type = 0; enemies[0].hp = 30; enemies[0].active = 1; enemies[0].hit_timer = 0;

    enemies[1].x = 320;  enemies[1].y = 130; enemies[1].vx = -1;
    enemies[1].type = 1; enemies[1].hp = 25; enemies[1].active = 1; enemies[1].hit_timer = 0;

    enemies[2].x = 460;  enemies[2].y = 160; enemies[2].vx = -2;
    enemies[2].type = 2; enemies[2].hp = 20; enemies[2].active = 1; enemies[2].hit_timer = 0;

    enemies[3].x = 640;  enemies[3].y = 160; enemies[3].vx = -1;
    enemies[3].type = 0; enemies[3].hp = 30; enemies[3].active = 1; enemies[3].hit_timer = 0;

    enemies[4].x = 820;  enemies[4].y = 152; enemies[4].vx = -1;
    enemies[4].type = 3; enemies[4].hp = 120; enemies[4].active = 1; enemies[4].hit_timer = 0;

    for (i = 5; i < 8; i++) {
        enemies[i].active = 0;
    }
}

void load_graphics(void) {
    /* Background palette (BG palette 0) */
    setPalette(&forgotten_pass_pal, 0, 16);

    /* Background tiles + map */
    bgInitTileSet(0, &forgotten_pass_pic, &forgotten_pass_pal, 0,
                  (&forgotten_pass_pic_end - &forgotten_pass_pic),
                  16*2, BG_16COLORS, BG1_TILE_ADDR);

    bgInitMapSet(0, &forgotten_pass_map,
                 (&forgotten_pass_map_end - &forgotten_pass_map),
                 SC_32x32, BG1_MAP_ADDR);

    /* Player + enemy sprite tiles (OBJ tiles) */
    oamInitGfxSet(&player_pic,
                  (&player_pic_end - &player_pic),
                  &player_pal, 16*2,
                  0, SPRITE_TILE_ADDR, OBJ_SIZE16_L32);

    /* Load enemy palette into sprite palette slot 1 (optional) */
    setPalette(&enemies_pal, 128 + 16, 16); /* sprite palettes start at 128 */
}

void update_player(u16 pad) {
    player.vx = 0;
    player.blocking = (pad & KEY_R) ? 1 : 0;

    if (!player.blocking) {
        if (pad & KEY_LEFT)  { player.vx = -2; player.facing = 1; }
        if (pad & KEY_RIGHT) { player.vx =  2; player.facing = 0; }
    }

    if ((pad & KEY_B) && player.on_ground) {
        player.vy = -7;
        player.on_ground = 0;
    }

    if ((pad & KEY_Y) && !player.attacking) {
        player.attacking = 1;
        player.attack_timer = 14;
    }

    if (player.attacking) {
        player.attack_timer--;
        if (player.attack_timer == 0) player.attacking = 0;
    }

    player.x += player.vx;
    player.vy += 1;
    player.y += player.vy;

    if (player.y >= 160) {
        player.y = 160;
        player.vy = 0;
        player.on_ground = 1;
    }

    if (player.x < 8)   player.x = 8;
    if (player.x > 960) player.x = 960;

    camera_x = player.x - 112;
    if (camera_x < 0)   camera_x = 0;
    if (camera_x > 768) camera_x = 768;

    if (player.invuln_timer > 0) player.invuln_timer--;
}

void update_enemies(void) {
    u8 i;
    s16 dist;

    for (i = 0; i < 8; i++) {
        if (!enemies[i].active) continue;
        if (enemies[i].hit_timer > 0) enemies[i].hit_timer--;

        dist = player.x - enemies[i].x;
        if (dist < 140 && dist > -140) {
            enemies[i].x += (dist > 0) ? 1 : -1;
        }
    }
}

void check_combat_collisions(void) {
    u8 i;
    s16 hx;
    u8 dmg;

    for (i = 0; i < 8; i++) {
        if (!enemies[i].active) continue;

        if (player.attacking && enemies[i].hit_timer == 0) {
            hx = player.facing ? (player.x - 28) : (player.x + 12);

            if (enemies[i].x >= hx && enemies[i].x <= hx + 28 &&
                enemies[i].y >= player.y - 24 && enemies[i].y <= player.y + 16) {

                if (enemies[i].hp > 15) enemies[i].hp -= 15;
                else enemies[i].hp = 0;

                enemies[i].hit_timer = 16;
                enemies[i].x += player.facing ? -10 : 10;

                if (enemies[i].hp == 0) {
                    enemies[i].active = 0;
                    if (enemies[i].type == 3) current_state = STATE_LEVEL_CLEAR;
                }
            }
        }

        if (player.invuln_timer == 0 &&
            player.x >= enemies[i].x - 14 && player.x <= enemies[i].x + 14 &&
            player.y >= enemies[i].y - 20 && player.y <= enemies[i].y + 20) {

            if (!player.blocking) {
                dmg = (enemies[i].type == 3) ? 20 : 10;
                if (player.hp > dmg) player.hp -= dmg;
                else player.hp = 0;

                player.invuln_timer = 45;
                if (player.hp == 0) current_state = STATE_GAMEOVER;
            }
        }
    }
}

void draw_sprites(void) {
    u8 i;
    s16 sx;

    /* Player (OAM entry 0) */
    sx = player.x - camera_x;
    oamSet(0, sx, player.y, 3, player.facing, 0, 0, 0);
    oamSetEx(0, OBJ_SMALL, OBJ_SHOW);

    /* Enemies (OAM entries 4, 8, 12, ...) */
    for (i = 0; i < 8; i++) {
        if (!enemies[i].active) {
            oamSetEx(4 + i * 4, OBJ_SMALL, OBJ_HIDE);
            continue;
        }
        sx = enemies[i].x - camera_x;
        if (sx < -16 || sx > 256) {
            oamSetEx(4 + i * 4, OBJ_SMALL, OBJ_HIDE);
        } else {
            oamSet(4 + i * 4, sx, enemies[i].y, 2, 0, 0, 4, 0); /* tile 4 = first enemy frame */
            oamSetEx(4 + i * 4, OBJ_SMALL, OBJ_SHOW);
        }
    }
}

int main(void) {
    u16 pad;
    u16 down;

    consoleInit();

    /* Load all graphics */
    load_graphics();

    /* Mode 1, only BG1 + sprites visible */
    setMode(BG_MODE1, 0);
    bgSetDisable(1);
    bgSetDisable(2);

    bgSetScroll(0, 0, 0);
    setScreenOn();

    /* Start on title for now – press Start/A to enter level */
    current_state = STATE_TITLE;

    while (1) {
        pad  = padsCurrent(0);
        down = padsDown(0);

        if (current_state == STATE_TITLE) {
            if (down & (KEY_START | KEY_A)) {
                init_level_1();
                current_state = STATE_PLAYING;
            }
        }
        else if (current_state == STATE_PLAYING) {
            if (down & KEY_START) {
                current_state = STATE_PAUSED;
            } else {
                update_player(pad);
                update_enemies();
                check_combat_collisions();

                /* Scroll background with camera */
                bgSetScroll(0, camera_x, 0);
            }
        }
        else if (current_state == STATE_PAUSED) {
            if (down & KEY_START) current_state = STATE_PLAYING;
        }
        else if (current_state == STATE_GAMEOVER || current_state == STATE_LEVEL_CLEAR) {
            if (down & (KEY_START | KEY_A)) current_state = STATE_TITLE;
        }

        /* Always update sprites while playing */
        if (current_state == STATE_PLAYING || current_state == STATE_PAUSED) {
            draw_sprites();
        }

        WaitForVBlank();
    }

    return 0;
}