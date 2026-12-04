#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static bool two;
static Input p2;
bool core_two_player(void) { return two; }
Input core_p2_input(void) { return p2; }

#include "../src/kits/reversi_kit.c"

int main(void) {
    reversi_kit_init();
    int p, c; counts(&p, &c);
    if (p != 2 || c != 2 || turn != 1) { printf("FAIL: init %d %d turn%d\n", p, c, turn); return 1; }
    if (!has_move(1)) { printf("FAIL: player has no move\n"); return 1; }

    int bx = -1, by = -1;
    for (int y = 0; y < B && bx < 0; y++) for (int x = 0; x < B; x++)
        if (flips(x, y, 1, false)) { bx = x; by = y; break; }
    if (bx < 0) { printf("FAIL: no legal move found\n"); return 1; }
    flips(bx, by, 1, true); bd[by][bx] = 1;
    counts(&p, &c);
    if (p <= 2) { printf("FAIL: no discs flipped\n"); return 1; }
    finish_move();
    if (turn != 2) { printf("FAIL: turn not cpu\n"); return 1; }

    two = true;
    reversi_kit_init();
    int mx = -1, my = -1;
    for (int y = 0; y < B && mx < 0; y++) for (int x = 0; x < B; x++)
        if (flips(x, y, 1, false)) { mx = x; my = y; break; }
    cx[0] = mx; cy[0] = my;
    Input act = { 0 };
    act.action = true;
    reversi_kit_update(act, 1.0f / 60.0f);
    if (turn != 2 || cpu_t != 0 || bd[my][mx] != 1) {
        printf("FAIL: 2p reversi turn=%d cpu=%.2f\n", turn, cpu_t);
        return 1;
    }

    printf("PASS reversi: player=%d cpu=%d move=%d,%d 2p=ok\n", p, c, bx, by);
    return 0;
}
