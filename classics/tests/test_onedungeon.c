#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 9; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/onedungeon_kit.c"
int main(void) {
    onedungeon_kit_init();
    Input jump = { 0 }; jump.action = true;
    onedungeon_kit_update(jump, 1.0f / 60.0f);
    if (vy >= 0) { printf("FAIL: jump vy=%.1f\n", vy); return 1; }
    onedungeon_kit_init();
    obj[0].alive = true; obj[0].type = 1; obj[0].x = HX + 30; obj[0].y = GROUND - 16;
    onedungeon_kit_update(jump, 1.0f / 60.0f);
    if (obj[0].alive || score < 40) { printf("FAIL: slash alive=%d score=%d\n", obj[0].alive, score); return 1; }
    printf("PASS onedungeon: score=%d\n", score);
    return 0;
}
