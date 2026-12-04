#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 9001;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/fps_kit.c"
int main(void) {
    fps_kit_init();
    if (health != 100 || ammo != 24 || level != 0 || nenemies < 1) {
        printf("FAIL: init hp=%d ammo=%d level=%d enemies=%d\n", health, ammo, level, nenemies);
        return 1;
    }
    if (map[(int)start_y * MW + (int)start_x] != 0) { printf("FAIL: start in wall\n"); return 1; }
    if (map[0] == 0) { printf("FAIL: missing border wall\n"); return 1; }

    memset(map, 0, sizeof map);
    enemies[0].alive = true;
    enemies[0].hp = 2;
    enemies[0].x = px + 2.0f;
    enemies[0].y = py;
    ang = 0;
    ammo = 5;
    fire_cd = 0;
    int hp0 = enemies[0].hp;
    fire();
    if (ammo != 4 || enemies[0].hp >= hp0) {
        printf("FAIL: shot ammo=%d hp=%d\n", ammo, enemies[0].hp);
        return 1;
    }
    if (enemies[0].alive) { printf("FAIL: husk survived\n"); return 1; }

    fps_kit_init();
    next_level();
    if (level != 1) { printf("FAIL: level 2 transition\n"); return 1; }
    next_level();
    if (level != 2) { printf("FAIL: level 3 transition\n"); return 1; }
    next_level();
    if (!won) { printf("FAIL: victory not reached\n"); return 1; }

    printf("PASS fps: map=%dx%d enemies=%d shot=ok levels=3\n", MW, MH, nenemies);
    return 0;
}
