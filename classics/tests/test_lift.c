#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 8; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/lift_kit.c"
int main(void) {
    lift_kit_init();
    floor_no = 0; waiting[0] = 2; ninside = 0;
    open_doors();
    if (ninside != 1 || waiting[0] != -1) { printf("FAIL: board inside=%d wait=%d\n", ninside, waiting[0]); return 1; }
    floor_no = 2; open_doors();
    if (ninside != 0 || delivered != 1) { printf("FAIL: deliver inside=%d delivered=%d\n", ninside, delivered); return 1; }
    printf("PASS lift: delivered=%d score=%d\n", delivered, score);
    return 0;
}
