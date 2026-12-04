#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 555;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/mine_kit.c"

int main(void) {
    mine_kit_setup(16, 16, 40);
    mine_kit_init();
    if (mw != 16 || mh != 16 || mines != 40 || cell != 15) {
        printf("FAIL: setup %d %d %d cell%d\n", mw, mh, mines, cell);
        return 1;
    }
    reveal(8, 8);
    if (!started || over) { printf("FAIL: first click\n"); return 1; }
    for (int y = 7; y <= 9; y++) for (int x = 7; x <= 9; x++)
        if (mine[x][y]) { printf("FAIL: mine in safe zone\n"); return 1; }
    int m = 0;
    for (int x = 0; x < mw; x++) for (int y = 0; y < mh; y++) m += mine[x][y];
    if (m != 40) { printf("FAIL: mine count %d\n", m); return 1; }

    mine_kit_setup(9, 9, 10);
    mine_kit_init();
    if (mw != 9 || mh != 9 || mines != 10 || cell != 24) {
        printf("FAIL: default setup\n"); return 1;
    }
    reveal(4, 4);
    for (int y = 3; y <= 5; y++) for (int x = 3; x <= 5; x++)
        if (mine[x][y]) { printf("FAIL: default safe zone\n"); return 1; }

    printf("PASS minexl: 16x16 40 mines, 9x9 10 mines\n");
    return 0;
}
