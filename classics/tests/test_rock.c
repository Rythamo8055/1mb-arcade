#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 710;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/rock_kit.c"
int main(void) {
    rock_kit_init();
    for (int i = 0; i < 28; i++) rocks[i].alive = false;
    for (int i = 0; i < 16; i++) bullets[i].alive = false;
    rocks[0] = (Rock){ 240, 135, 0, 0, 3, true, 0 };
    bullets[0] = (Bullet){ 240 + 24, 135, 0, 0, 1, true, false };
    int s0 = score;
    rock_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (score <= s0 || rocks[0].alive) { printf("FAIL: edge hit score=%d alive=%d\n", score, rocks[0].alive); return 1; }

    rock_kit_init();
    for (int i = 0; i < 28; i++) rocks[i].alive = false;
    for (int i = 0; i < 16; i++) bullets[i].alive = false;
    rocks[0] = (Rock){ ship.x + 24, ship.y, 0, 0, 3, true, 0 };
    int l0 = lives; invuln = 0;
    rock_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (lives != l0 - 1) { printf("FAIL: ship edge collision lives=%d\n", lives); return 1; }

    printf("PASS rock: edge bullet + ship collision\n");
    return 0;
}
