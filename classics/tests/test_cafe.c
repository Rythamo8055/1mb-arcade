#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 7; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/cafe_kit.c"
int main(void) {
    cafe_kit_init();
    cust[0].active = true; cust[0].n = 2; cust[0].order[0] = 0; cust[0].order[1] = 1;
    selected = 0; ntray = 2; tray[0] = 0; tray[1] = 1;
    serve();
    if (served != 1 || score <= 0 || cust[0].active) { printf("FAIL: serve=%d score=%d\n", served, score); return 1; }
    printf("PASS cafe: served=%d score=%d\n", served, score);
    return 0;
}
