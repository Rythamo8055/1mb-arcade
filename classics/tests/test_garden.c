#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 6; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/garden_kit.c"
static void click(int x, int y) {
    Input in = { 0 }; in.mouse_left = true;
    in.mouse_gx = OX + x * CELLW + 2; in.mouse_gy = OY + y * CELLH + 2;
    garden_kit_update(in, 1.0f / 60.0f);
}
int main(void) {
    garden_kit_init();
    click(0, 0);
    if (plot[0][0] != 1 || coins != 2) { printf("FAIL: plant %d coins%d\n", plot[0][0], coins); return 1; }
    plot[0][0] = 3; grow[0][0] = 1;
    click(0, 0);
    if (plot[0][0] != 0 || coins != 5 || harvests != 1) { printf("FAIL: harvest %d coins%d h%d\n", plot[0][0], coins, harvests); return 1; }
    printf("PASS garden: harvest=%d coins=%d\n", harvests, coins);
    return 0;
}
