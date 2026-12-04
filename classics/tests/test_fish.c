#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 5; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/fish_kit.c"
int main(void) {
    fish_kit_init();
    hy = 230; fish[0].x = bx; fish[0].y = 230;
    fish_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (caught != 1 || score <= 0) { printf("FAIL: catch=%d score=%d\n", caught, score); return 1; }
    printf("PASS fish: caught=%d score=%d\n", caught, score);
    return 0;
}
