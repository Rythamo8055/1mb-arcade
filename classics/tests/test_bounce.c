#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 3; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/bounce_kit.c"
int main(void) {
    bounce_kit_init();
    plats[0].x = 220; plats[0].y = 252; plats[0].w = 60;
    px = 232; py = 210; vy = 0;
    int bounced = 0;
    for (int i = 0; i < 120; i++) {
        bounce_kit_update((Input){ 0 }, 1.0f / 60.0f);
        if (vy < -100) bounced = 1;
    }
    if (!bounced) { printf("FAIL: no bounce py=%.1f vy=%.1f\n", py, vy); return 1; }
    printf("PASS bounce: py=%.1f vy=%.1f score=%d\n", py, vy, score);
    return 0;
}
