#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 10; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/boom_kit.c"
int main(void) {
    boom_kit_init();
    tile[1][3] = 2; bushes = 1;
    blow(3, 1);
    if (tile[1][3] != 0 || bushes != 0) { printf("FAIL: blow tile=%d bushes=%d\n", tile[1][3], bushes); return 1; }
    printf("PASS boom: bushes=%d score=%d\n", bushes, score);
    return 0;
}
