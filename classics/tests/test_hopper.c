#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 707;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/hopper_kit.c"
int main(void) {
    hopper_kit_init();
    if (level != 1 || lives != 3 || homes != 0) { printf("FAIL: init\n"); return 1; }
    if (river[0][0].x < -river[0][0].w || river[0][0].x > SCREEN_W + river[0][0].w) {
        printf("FAIL: procedural river position %.1f\n", river[0][0].x); return 1;
    }
    for (int i = 0; i < 4; i++) home[i] = true;
    homes = 4;
    fly_home = 4;
    frog_col = 13;
    int s0 = score;
    home_reached();
    if (level != 2 || homes != 0 || score <= s0) {
        printf("FAIL: endless level level=%d homes=%d score=%d\n", level, homes, score); return 1;
    }
    printf("PASS hopper: endless level=%d homes=%d\n", level, homes);
    return 0;
}
