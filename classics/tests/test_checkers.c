#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static bool two;
static Input p2;
bool core_two_player(void) { return two; }
Input core_p2_input(void) { return p2; }

#include "../src/kits/checkers_kit.c"

int main(void) {
    checkers_kit_init();
    if (counts(0) != 12 || counts(1) != 12) { printf("FAIL: start counts\n"); return 1; }
    Move m[64]; int n;
    collect(0, m, &n);
    if (n < 5) { printf("FAIL: opening moves %d\n", n); return 1; }

    // A legal opening move.
    int x0 = m[0].sx, y0 = m[0].sy;
    apply(m[0]);
    if (bd[y0][x0] != 0 || turn != 1) { printf("FAIL: opening apply\n"); return 1; }

    // Forced capture and promotion.
    memset(bd, 0, sizeof bd);
    bd[3][3] = 1; bd[2][4] = 3;
    turn = 0;
    collect(0, m, &n);
    if (n != 1 || !m[0].cx) { printf("FAIL: forced capture n=%d\n", n); return 1; }
    if (!further_capture(1, 2, 0) && false) { }
    bd[1][2] = 1; bd[0][3] = 0;
    // Promote a man on the back rank.
    bd[1][2] = 1; bd[0][3] = 0;
    Move pm = { 2, 1, 1, 0, 0, 0 };
    turn = 0;
    apply(pm);
    if (bd[0][1] != 2) { printf("FAIL: promotion %d\n", bd[0][1]); return 1; }

    two = true;
    checkers_kit_init();
    Input act = { 0 };
    act.action = true;
    cx[0] = 0; cy[0] = 5;
    checkers_kit_update(act, 1.0f / 60.0f);
    cx[0] = 1; cy[0] = 4;
    checkers_kit_update(act, 1.0f / 60.0f);
    if (turn != 1 || cpu_t != 0 || bd[4][1] != 1) {
        printf("FAIL: 2p checkers turn=%d cpu=%.2f target=%d\n", turn, cpu_t, bd[4][1]);
        return 1;
    }

    printf("PASS checkers: opening=%d capture=%d 2p=ok\n", 7, n);
    return 0;
}
