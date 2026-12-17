/*
 * THE SILENT SWORD - SNES Side-Scrolling Action Battle Game
 * Level 1: THE FORGOTTEN PASS
 * Target: PVSnesLib / 65816 / 256x224 LoROM
 */
#include <snes.h>
#include "game.h"

GameState current_state = STATE_TITLE;
Player player;
Enemy enemies[8];
s16 camera_x = 0;
u8 bgm_volume = 100;
u8 menu_cursor = 0;

void init_level_1(void) {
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

    /* Level 1: The Forgotten Pass */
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

    enemies[5].active = 0;
    enemies[6].active = 0;
    enemies[7].active = 0;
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
        if (player.attack_timer == 0) {
            player.attacking = 0;
        }
    }

    player.x += player.vx;
    player.vy += 1; /* gravity */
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

    if (player.invuln_timer > 0) {
        player.invuln_timer--;
    }
}

void update_enemies(void) {
    u8 i;
    s16 dist;

    for (i = 0; i < 8; i++) {
        if (!enemies[i].active) continue;

        if (enemies[i].hit_timer > 0) {
            enemies[i].hit_timer--;
        }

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

        /* Player sword hitbox */
        if (player.attacking && enemies[i].hit_timer == 0) {
            hx = player.facing ? (player.x - 28) : (player.x + 12);

            if (enemies[i].x >= hx && enemies[i].x <= hx + 28 &&
                enemies[i].y >= player.y - 24 && enemies[i].y <= player.y + 16) {

                if (enemies[i].hp > 15) {
                    enemies[i].hp -= 15;
                } else {
                    enemies[i].hp = 0;
                }

                enemies[i].hit_timer = 16;
                enemies[i].x += player.facing ? -10 : 10;

                if (enemies[i].hp == 0) {
                    enemies[i].active = 0;
                    if (enemies[i].type == 3) {
                        current_state = STATE_LEVEL_CLEAR;
                    }
                }
            }
        }

        /* Enemy contact damage */
        if (player.invuln_timer == 0 &&
            player.x >= enemies[i].x - 14 && player.x <= enemies[i].x + 14 &&
            player.y >= enemies[i].y - 20 && player.y <= enemies[i].y + 20) {

            if (!player.blocking) {
                dmg = (enemies[i].type == 3) ? 20 : 10;

                if (player.hp > dmg) {
                    player.hp -= dmg;
                } else {
                    player.hp = 0;
                }

                player.invuln_timer = 45;

                if (player.hp == 0) {
                    current_state = STATE_GAMEOVER;
                }
            }
        }
    }
}

int main(void) {
    u16 pad;
    u16 down;

    consoleInit();
    setPaletteColor(0, COL_BLACK);
    setMode(BG_MODE1, 0);
    setScreenOn();

    while (1) {
        pad  = padsCurrent(0);
        down = padsDown(0);

        if (current_state == STATE_TITLE) {
            if (down & KEY_UP)   menu_cursor = (menu_cursor + 3) % 4;
            if (down & KEY_DOWN) menu_cursor = (menu_cursor + 1) % 4;

            if (down & (KEY_START | KEY_A)) {
                if (menu_cursor == 0) {
                    init_level_1();
                    current_state = STATE_PLAYING;
                }
            }
        }
        else if (current_state == STATE_PLAYING) {
            if (down & KEY_START) {
                current_state = STATE_PAUSED;
            } else {
                update_player(pad);
                update_enemies();
                check_combat_collisions();
            }
        }
        else if (current_state == STATE_PAUSED) {
            if (down & KEY_START) {
                current_state = STATE_PLAYING;
            }
        }
        else if (current_state == STATE_GAMEOVER || current_state == STATE_LEVEL_CLEAR) {
            if (down & (KEY_START | KEY_A)) {
                current_state = STATE_TITLE;
            }
        }

        WaitForVBlank();
    }

    return 0;
}