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
    camera_x = 0;

    // Populate Level 1: The Forgotten Pass
    enemies[0] = (Enemy){180, 160, -1, 0, 30, 1, 0}; // Hollow Soldier
    enemies[1] = (Enemy){320, 130, -1, 1, 25, 1, 0}; // Ashen Wraith
    enemies[2] = (Enemy){460, 160, -2, 2, 20, 1, 0}; // Iron Hound
    enemies[3] = (Enemy){640, 160, -1, 0, 30, 1, 0}; // Hollow Soldier
    enemies[4] = (Enemy){820, 152, -1, 3, 120, 1, 0}; // Gatekeeper Mini-Boss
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
        if (player.attack_timer == 0) player.attacking = 0;
    }

    player.x += player.vx;
    player.vy += 1; // gravity
    player.y += player.vy;

    if (player.y >= 160) {
        player.y = 160;
        player.vy = 0;
        player.on_ground = 1;
    }

    if (player.x < 8) player.x = 8;
    if (player.x > 960) player.x = 960;

    camera_x = player.x - 112;
    if (camera_x < 0) camera_x = 0;
    if (camera_x > 768) camera_x = 768;

    if (player.invuln_timer > 0) player.invuln_timer--;
}

void update_enemies(void) {
    u8 i;
    for (i = 0; i < 8; i++) {
        if (!enemies[i].active) continue;
        if (enemies[i].hit_timer > 0) enemies[i].hit_timer--;

        s16 dist = player.x - enemies[i].x;
        if (dist < 140 && dist > -140) {
            enemies[i].x += (dist > 0) ? 1 : -1;
        }
    }
}

void check_combat_collisions(void) {
    u8 i;
    for (i = 0; i < 8; i++) {
        if (!enemies[i].active) continue;

        // Player sword hitbox
        if (player.attacking && enemies[i].hit_timer == 0) {
            s16 hx = player.facing ? (player.x - 28) : (player.x + 12);
            if (enemies[i].x >= hx && enemies[i].x <= hx + 28 &&
                enemies[i].y >= player.y - 24 && enemies[i].y <= player.y + 16) {
                enemies[i].hp = (enemies[i].hp > 15) ? (enemies[i].hp - 15) : 0;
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

        // Enemy contact damage
        if (player.invuln_timer == 0 &&
            player.x >= enemies[i].x - 14 && player.x <= enemies[i].x + 14 &&
            player.y >= enemies[i].y - 20 && player.y <= enemies[i].y + 20) {
            if (!player.blocking) {
                u8 dmg = (enemies[i].type == 3) ? 20 : 10;
                player.hp = (player.hp > dmg) ? (player.hp - dmg) : 0;
                player.invuln_timer = 45;
                if (player.hp == 0) {
                    current_state = STATE_GAMEOVER;
                }
            }
        }
    }
}

int main(void) {
    consoleInit();
    setPaletteColor(0, COL_BLACK);
    setMode(BG_MODE1, 0);
    setScreenOn();

    while (1) {
        u16 pad = padsCurrent(0);
        u16 down = padsDown(0);

        if (current_state == STATE_TITLE) {
            if (down & KEY_UP)   menu_cursor = (menu_cursor + 3) % 4;
            if (down & KEY_DOWN) menu_cursor = (menu_cursor + 1) % 4;
            if (down & (KEY_START | KEY_A)) {
                if (menu_cursor == 0) {
                    init_level_1();
                    current_state = STATE_PLAYING;
                }
            }
        } else if (current_state == STATE_PLAYING) {
            if (down & KEY_START) {
                current_state = STATE_PAUSED;
            } else {
                update_player(pad);
                update_enemies();
                check_combat_collisions();
            }
        } else if (current_state == STATE_PAUSED) {
            if (down & KEY_START) current_state = STATE_PLAYING;
        } else if (current_state == STATE_GAMEOVER || current_state == STATE_LEVEL_CLEAR) {
            if (down & (KEY_START | KEY_A)) {
                current_state = STATE_TITLE;
            }
        }

        WaitForVBlank();
    }
    return 0;
}
