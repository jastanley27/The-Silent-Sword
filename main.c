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

GameState current_state = STATE_TITLE;
Player player;
Enemy enemies[ENEMY_COUNT];
s16 camera_x;
u8 boss_hp;
u8 bgm_volume;
u8 enemy_tile_base;

u8 last_hud_state = 0xFF;
u8 last_hud_hp = 0xFF;
u8 last_hud_boss_hp = 0xFF;
u8 last_hud_guard = 0xFF;
u8 hide_player;

/* Sprites are 32x32 frames in a 4-frame row: frame n starts at tile n*4. */
#define FRAME_TILES  4

/* Sprite palette slots: player = 0 (CGRAM 128), enemies = 1 (CGRAM 144) */
#define PLAYER_PAL 0
#define ENEMY_PAL  1

/* OAM IDs */
#define PLAYER_OAM 0
#define ENEMY_OAM(i) (1 + (i))

static u16 clamp_camera(s16 x) {
    s16 cam = x - SCREEN_WIDTH / 2;
    if (cam < 0) cam = 0;
    if (cam > CAMERA_MAX) cam = CAMERA_MAX;
    return (u16)cam;
}

static u16 hit_player(u16 enemy_x) {
    u16 dx;
    s16 rel;

    if (player.invuln_timer) return 0;

    rel = (s16)(enemy_x - player.x);
    dx = (rel < 0) ? (u16)(-rel) : (u16)rel;
    if (dx > 32) return 0;

    if (player.blocking) {
        player.invuln_timer = INVULN_FRAMES / 2;
        return 0;
    }

    if (player.hp > PLAYER_DAMAGE) {
        player.hp -= PLAYER_DAMAGE;
    } else {
        player.hp = 0;
        current_state = STATE_GAMEOVER;
    }

    player.invuln_timer = INVULN_FRAMES;
    player.hit_stun = HIT_STUN;
    return 1;
}

static void init_player(void) {
    player.x = 64;
    player.y = GROUND_Y;
    player.vx = 0;
    player.vy = 0;
    player.hp = 100;
    player.max_hp = 100;
    player.facing = 1;
    player.on_ground = 1;
    player.attacking = 0;
    player.attack_timer = 0;
    player.blocking = 0;
    player.invuln_timer = 0;
    player.hit_stun = 0;
    player.anim_frame = PLAYER_FRAME_IDLE;
    player.anim_timer = 0;
    hide_player = 0;
}

static void init_enemies(void) {
    u8 i;
    s16 positions[ENEMY_COUNT];
    u8 types[ENEMY_COUNT];

    positions[0] = 300;
    positions[1] = 420;
    positions[2] = 540;
    positions[3] = 660;
    positions[4] = 800;
    positions[5] = 930;
    positions[6] = 1010;
    positions[7] = 1100;

    types[0] = ENEMY_SOLDIER;
    types[1] = ENEMY_WRAITH;
    types[2] = ENEMY_HOUND;
    types[3] = ENEMY_SOLDIER;
    types[4] = ENEMY_BOSS;
    types[5] = ENEMY_WRAITH;
    types[6] = ENEMY_HOUND;
    types[7] = ENEMY_SOLDIER;

    for (i = 0; i < ENEMY_COUNT; i++) {
        enemies[i].x = positions[i];
        enemies[i].y = GROUND_Y;
        enemies[i].vx = 0;
        enemies[i].type = types[i];
        enemies[i].hp = (types[i] == ENEMY_BOSS) ? 100 : 40;
        enemies[i].active = 1;
        enemies[i].hit_timer = 0;
        enemies[i].facing = 0;
    }

    boss_hp = 100;
}

static void load_graphics(void) {
    /* BG1 tiles + palette */
    bgInitTileSet(0, &forgotten_pass_pic, &forgotten_pass_pal, 0,
                  (&forgotten_pass_pic_end - &forgotten_pass_pic),
                  (&forgotten_pass_pal_end - &forgotten_pass_pal),
                  BG_16COLORS, BG1_TILE_ADDR);

    bgInitMapSet(0, &forgotten_pass_map,
                 (&forgotten_pass_map_end - &forgotten_pass_map),
                 SC_32x32, BG1_MAP_ADDR);

    /* Player tiles + palette -> sprite palette 0 */
    oamInitGfxSet(&player_pic, (&player_pic_end - &player_pic),
                  &player_pal, (&player_pal_end - &player_pal),
                  PLAYER_PAL, SPRITE_TILE_ADDR, OBJ_SIZE16_L32);

    /* Enemy tiles after player tiles, aligned to 16-tile row */
    enemy_tile_base = ((((u16)(&player_pic_end - &player_pic)) >> 5) + 15) & 0xFFF0;
    dmaCopyVram(&enemies_pic, SPRITE_TILE_ADDR + enemy_tile_base * 16,
                (&enemies_pic_end - &enemies_pic));

    /* Enemy palette -> sprite palette 1 (CGRAM 128 + 16) */
    dmaCopyCGram(&enemies_pal, 128 + ENEMY_PAL * 16,
                 (&enemies_pal_end - &enemies_pal));
}

static void update_player(u16 pad) {
    s16 vx = 0;
    u16 attack_down;

    if (player.hit_stun) {
        player.hit_stun--;
        player.invuln_timer = (player.invuln_timer > 0) ?
                              (player.invuln_timer - 1) : 0;
        player.anim_frame = PLAYER_FRAME_IDLE;
        return;
    }

    if (player.invuln_timer) {
        player.invuln_timer--;
    }

    player.blocking = (pad & KEY_R) ? 1 : 0;

    if (pad & KEY_LEFT) {
        vx = -PLAYER_SPEED;
        player.facing = 1;
    } else if (pad & KEY_RIGHT) {
        vx = PLAYER_SPEED;
        player.facing = 0;
    }

    player.vx = vx;
    player.x += vx;
    if (player.x < 16) player.x = 16;
    if (player.x > LEVEL_WIDTH - 16) player.x = LEVEL_WIDTH - 16;

    attack_down = pad & KEY_Y;
    if (attack_down && !player.attacking) {
        player.attacking = 1;
        player.attack_timer = ATTACK_FRAMES;
        player.anim_frame = PLAYER_FRAME_SLASH;
    }

    if (player.attacking) {
        player.attack_timer--;
        if (player.attack_timer == 0) {
            player.attacking = 0;
            player.anim_frame = PLAYER_FRAME_IDLE;
        }
    } else if (vx != 0) {
        player.anim_timer++;
        if (player.anim_timer >= 8) {
            player.anim_timer = 0;
            player.anim_frame =
                (player.anim_frame == PLAYER_FRAME_WALK1) ?
                PLAYER_FRAME_WALK2 : PLAYER_FRAME_WALK1;
        }
    } else {
        player.anim_frame = PLAYER_FRAME_IDLE;
    }

    if ((pad & KEY_B) && player.on_ground) {
        player.vy = JUMP_SPEED;
        player.on_ground = 0;
    }

    if (!player.on_ground) {
        player.y += player.vy;
        player.vy++;
        if (player.y >= GROUND_Y) {
            player.y = GROUND_Y;
            player.vy = 0;
            player.on_ground = 1;
        }
    }
}

static void update_enemies(void) {
    u8 i;
    s16 dx;
    s16 dist;

    for (i = 0; i < ENEMY_COUNT; i++) {
        if (!enemies[i].active) continue;

        dx = player.x - enemies[i].x;
        dist = (dx < 0) ? -dx : dx;
        enemies[i].facing = (dx < 0) ? 1 : 0;

        if (dist < CHASE_RANGE) {
            enemies[i].vx = (dx < 0) ? -1 : 1;
            enemies[i].x += enemies[i].vx;
        } else {
            enemies[i].vx = 0;
        }

        if (player.attacking && player.attack_timer > ATTACK_FRAMES / 2) {
            if (dist < 36) {
                if (enemies[i].hit_timer == 0) {
                    enemies[i].hit_timer = 8;
                    if (enemies[i].hp > 15) {
                        enemies[i].hp -= 15;
                    } else {
                        enemies[i].hp = 0;
                        enemies[i].active = 0;
                        if (enemies[i].type == ENEMY_BOSS) boss_hp = 0;
                    }
                }
            }
        }

        if (enemies[i].hit_timer) {
            enemies[i].hit_timer--;
        }

        hit_player(enemies[i].x);
    }

    if (boss_hp == 0) {
        current_state = STATE_LEVEL_CLEAR;
    }
}

static void check_combat_collisions(void) {
    u8 i;
    s16 dx;
    s16 dist;

    for (i = 0; i < ENEMY_COUNT; i++) {
        if (!enemies[i].active) continue;

        dx = player.x - enemies[i].x;
        dist = (dx < 0) ? -dx : dx;
        if (dist < 24) {
            if (player.attacking) {
                if (player.attack_timer > ATTACK_FRAMES / 2) {
                    if (enemies[i].hp > 15) {
                        enemies[i].hp -= 15;
                    } else {
                        enemies[i].hp = 0;
                        enemies[i].active = 0;
                        if (enemies[i].type == ENEMY_BOSS) boss_hp = 0;
                    }
                }
            }
        }
    }
}

static void draw_sprites(void) {
    u8 i;
    u8 id;
    s16 sx;

    /* Player: 32x32, 4-frame row */
    sx = player.x - camera_x;
    if (hide_player) {
        oamSetEx(0, OBJ_LARGE, OBJ_HIDE);
    } else {
        oamSet(0, sx, player.y, 3, player.facing, 0,
               player.anim_frame * FRAME_TILES, PLAYER_PAL);
        oamSetEx(0, OBJ_LARGE, OBJ_SHOW);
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
    for (i = 0; i < ENEMY_COUNT; i++) {
        oamSetEx(ENEMY_OAM(i), OBJ_LARGE, OBJ_HIDE);
    }
}

static void reset_game(void) {
    init_player();
    init_enemies();
    camera_x = 0;
    hide_sprites();
}

static void update_hud(void) {
    if (last_hud_state == current_state &&
        last_hud_hp == player.hp &&
        last_hud_boss_hp == boss_hp &&
        last_hud_guard == player.blocking) {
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
        consoleDrawText(1, 0, "HP:%3d  %s", player.hp, player.blocking ? "GUARD" : "     ");
        if (enemies[4].active && (player.x > 640)) {
            consoleDrawText(17, 0, "BOSS:%3d", boss_hp);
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
}

static void go_title(void) {
    hide_sprites();
    camera_x = 0;
    bgSetScroll(0, 0, 0);
    current_state = STATE_TITLE;
    last_hud_state = (GameState)0xFF;
}

int main(void) {
    u16 pad;
    u16 down;

    consoleInit();
    consoleSetTextMapPtr(0x6C00);
    consoleSetTextGfxPtr(0x5000);
    consoleInitDefaultText(0);

    load_graphics();
    hide_sprites();

    /* Mode 1: BG1 = level, BG2 = disabled, BG3 = HUD text */
    setMode(BG_MODE1, 0);
    bgSetDisable(1);
    bgSetEnable(2);

    bgSetScroll(0, 0, 0);
    setScreenOn();

    current_state = STATE_TITLE;
    update_hud();

    reset_game();

    while (1) {
        pad = padsCurrent(0);
        down = padsDown(0);

        if (current_state == STATE_TITLE) {
            if (down & KEY_START) {
                reset_game();
                current_state = STATE_PLAYING;
            }
        } else if (current_state == STATE_PLAYING) {
            update_player(pad);
            update_enemies();
            check_combat_collisions();

            if (down & KEY_START) {
                current_state = STATE_PAUSED;
            }

            camera_x = clamp_camera(player.x);
            bgSetScroll(0, camera_x, 0);
            draw_sprites();
        } else if (current_state == STATE_PAUSED) {
            if (down & KEY_START) {
                current_state = STATE_PLAYING;
            }
        } else if (current_state == STATE_GAMEOVER) {
            if (down & KEY_START) {
                go_title();
            }
        } else if (current_state == STATE_LEVEL_CLEAR) {
            if (down & KEY_START) {
                go_title();
            }
        }

        update_hud();
        WaitForVBlank();
        oamUpdate();
    }

    return 0;
}