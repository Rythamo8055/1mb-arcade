#include <stdio.h>
#include <string.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }
static unsigned rng = 4242;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

#include "../src/kits/lights_kit.c"

static int tick(Input in) { lights_kit_update(in, 1.0f / 60.0f); return 0; }

int main(void) {
    lights_kit_init();
    int lit0 = 0;
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (lit[y][x]) lit0++;
    if (lit0 == 0) { printf("FAIL: empty start\n"); return 1; }

    memset(lit, 0, sizeof lit);
    curx = 2; cury = 2; moves = 0;
    Input act = { 0 };
    act.action = true;
    tick(act);
    int n = 0;
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (lit[y][x]) n++;
    if (n != 5) { printf("FAIL: cross lit %d\n", n); return 1; }
    if (moves != 1) { printf("FAIL: moves %d\n", moves); return 1; }

    // A plus-shaped set clears with one press of the centre.
    memset(lit, 0, sizeof lit);
    lit[2][2] = lit[1][2] = lit[3][2] = lit[2][1] = lit[2][3] = true;
    curx = 2; cury = 2; won = false;
    tick(act);
    if (!won) { printf("FAIL: win not detected\n"); return 1; }

    printf("PASS lights: start=%d moves=%d won=%d\n", lit0, moves, won);
    return 0;
}
