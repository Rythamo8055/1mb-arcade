#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 5150;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/lum_kit.c"
int main(void) {
    lum_kit_init();
    if (nplat < 15 || wax != 100 || lit_count != 0) { printf("FAIL lum init\n"); return 1; }
    start_t = 0;
    on_ground = true; py = 210;
    Input jump = { 0 }; jump.action = true;
    lum_kit_update(jump, 1.0f / 60.0f);
    if (wax != 95 || vy >= 0) { printf("FAIL lum jump wax=%.0f vy=%.0f\n", wax, vy); return 1; }
    lum_kit_init(); start_t = 0; on_ground = true; py = 210; wax = 100;
    int before = nplat;
    Input drip = { 0 }; drip.down_pressed = true;
    lum_kit_update(drip, 1.0f / 60.0f);
    if (wax != 85 || nplat <= before) { printf("FAIL lum drip wax=%.0f n=%d\n", wax, nplat); return 1; }
    lum_kit_init(); start_t = 0;
    px = torches[0].x - 7; py = 200;
    lum_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (lit_count != 1 || wax < 100) { printf("FAIL lum torch lit=%d wax=%.0f\n", lit_count, wax); return 1; }
    for (int i = 1; i < 4; i++) { px = torches[i].x - 7; py = 200; lum_kit_update((Input){ 0 }, 1.0f / 60.0f); }
    px = 1660; py = 200;
    lum_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) { printf("FAIL lum beacon\n"); return 1; }
    printf("PASS lum: jump/drip cost, torches, beacon\n");
    return 0;
}
