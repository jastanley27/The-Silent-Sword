/*
 * THE SILENT SWORD - Level 1: THE FORGOTTEN PASS
 * Background + player + enemy sprites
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
Enemy enemies[ENEMY_COUNT];
s16 camera_x = 0;
u8 bgm_volume = 100;

/*
 * VRAM layout (word addresses, Mode 1):
 *   0x0000-0x3FFF  BG1 tiles   (up to 1024 4bpp tiles)
 *   0x4000-0x5FFF  sprite tiles (player, then enemies)
 *   0x6800         BG1 map
 */
#define BG1_TILE_ADDR     0x0000
#define SPRITE_TILE_ADDR  0x4000
#define BG1_MAP_ADDR      0x6800

/* Tile spacing between enemy types in the enemy sheet (one 16x16 cell = 2 tiles). */
#define ENEMY_FRAME_STRIDE 2

/* Sprite palette slots: player = 0 (CGRAM 128), enemies = 1 (CGRAM 144) */
#define PLAYER_PAL 0
#define ENEMY_PAL  1

/* OAM ids: player = 0, enemy i = 4 + i*4 */
#define ENEMY_OAM(i) (4 + ((i) << 2))

static u16 enemy_tile_base;

static void spawn_enemy(u8 i, s16 x, s16 y, u8 type, u8 hp, s16 speed) {
    enemies[i].x = x;
    enemies[i].y = y;
    enemies[i].vx = speed;
    enemies[i].type = type;
    enemies[i].hp = hp;
    enemies[i].active = 1;
    enemies[i].hit_timer = 0;
}

static void init_level_1(void) {
    u8 i;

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
    camera_x = 0;

    for (i = 0; i < ENEMY_COUNT; i++) {
        enemies[i].active = 0;
    }

    spawn_enemy(0, 180, 160, ENEMY_SOLDIER, 30,  1);
    spawn_enemy(1, 320, 130, ENEMY_WRAITH,  25,  1);
    spawn_enemy(2, 460, 160, ENEMY_HOUND,   20,  2);
    spawn_enemy(3, 640, 160, ENEMY_SOLDIER, 30,  1);
    spawn_enemy(4, 820, 152, ENEMY_BOSS,   120,  1);
}

static void load_graphics(void) {
    /* BG tiles + palette (bgInitTileSet loads the palette into BG palette 0) */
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

    /* Enemy tiles go right after the player's, rounded up to a 16-tile row.
       4bpp tile = 32 bytes = 16 VRAM words. Keep the total under 256 tiles. */
    enemy_tile_base = ((((u16)(&player_pic_end - &player_pic)) >> 5) + 15) & 0xFFF0;
    dmaCopyVram(&enemies_pic, SPRITE_TILE_ADDR + enemy_tile_base * 16,
                (&enemies_pic_end - &enemies_pic));

    /* Enemy palette -> sprite palette 1 (CGRAM index 128 + 16) */
    dmaCopyCGram(&enemies_pal, 128 + ENEMY_PAL * 16,
                 (&enemies_pal_end - &enemies_pal));
}

static void update_player(u16 pad) {
    player.vx = 0;
    player.blocking = (pad & KEY_R) ? 1 : 0;

    if (!player.blocking) {
        if (pad & KEY_LEFT)  { player.vx = -PLAYER_SPEED; player.facing = 1; }
        if (pad & KEY_RIGHT) { player.vx =  PLAYER_SPEED; player.facing = 0; }
    }

    if ((pad & KEY_B) && player.on_ground) {
        player.vy = JUMP_SPEED;
        player.on_ground = 0;
    }

    if ((pad & KEY_Y) && !player.attacking) {
        player.attacking = 1;
        player.attack_timer = ATTACK_FRAMES;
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
}

static void update_enemies(void) {
    u8 i;
    s16 dist;

    for (i = 0; i < ENEMY_COUNT; i++) {
        if (!enemies[i].active) continue;
        if (enemies[i].hit_timer > 0) enemies[i].hit_timer--;

        dist = player.x - enemies[i].x;
        if (dist > 0 && dist < CHASE_RANGE)        enemies[i].x += enemies[i].vx;
        else if (dist < 0 && dist > -CHASE_RANGE)  enemies[i].x -= enemies[i].vx;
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
        if (enemies[i].active && player.invuln_timer == 0 && !player.blocking &&
            player.x >= enemies[i].x - 14 && player.x <= enemies[i].x + 14 &&
            player.y >= enemies[i].y - 20 && player.y <= enemies[i].y + 20) {

            dmg = (enemies[i].type == ENEMY_BOSS) ? 20 : 10;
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

    /* Player */
    sx = player.x - camera_x;
    oamSet(0, sx, player.y, 3, player.facing, 0, 0, PLAYER_PAL);
    oamSetEx(0, OBJ_SMALL, OBJ_SHOW);

    /* Enemies */
    for (i = 0; i < ENEMY_COUNT; i++) {
        id = ENEMY_OAM(i);
        sx = enemies[i].x - camera_x;

        if (!enemies[i].active || sx < -16 || sx > SCREEN_WIDTH) {
            oamSetEx(id, OBJ_SMALL, OBJ_HIDE);
        } else {
            oamSet(id, sx, enemies[i].y, 2, 0, 0,
                   enemy_tile_base + enemies[i].type * ENEMY_FRAME_STRIDE,
                   ENEMY_PAL);
            oamSetEx(id, OBJ_SMALL, OBJ_SHOW);
        }
    }
}

static void hide_sprites(void) {
    u8 i;

    oamSetEx(0, OBJ_SMALL, OBJ_HIDE);
    for (i = 0; i < ENEMY_COUNT; i++) {
        oamSetEx(ENEMY_OAM(i), OBJ_SMALL, OBJ_HIDE);
    }
}

static void go_title(void) {
    hide_sprites();
    camera_x = 0;
    bgSetScroll(0, 0, 0);
    current_state = STATE_TITLE;
}

int main(void) {
    u16 pad;
    u16 down;

    consoleInit();
    load_graphics();

    /* Mode 1, only BG1 + sprites visible */
    setMode(BG_MODE1, 0);
    bgSetDisable(1);
    bgSetDisable(2);

    bgSetScroll(0, 0, 0);
    setScreenOn();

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
                bgSetScroll(0, camera_x, 0);
                draw_sprites();
            }
        }
        else if (current_state == STATE_PAUSED) {
            if (down & KEY_START) current_state = STATE_PLAYING;
        }
        else { /* GAMEOVER or LEVEL_CLEAR */
            if (down & (KEY_START | KEY_A)) go_title();
        }

        WaitForVBlank();
    }

    return 0;
}