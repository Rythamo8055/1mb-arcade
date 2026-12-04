#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 77;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/dice_kit.c"

static int eval(int a, int b, int c, int d, int e) {
    dice[0] = a; dice[1] = b; dice[2] = c; dice[3] = d; dice[4] = e;
    return evaluate();
}

int main(void) {
    dice_kit_init();
    if (hand != 1 || rolls != 1) { printf("FAIL: init\n"); return 1; }
    if (eval(6,6,6,6,6) != 7) { printf("FAIL: five\n"); return 1; }
    if (eval(6,6,6,6,2) != 6) { printf("FAIL: four\n"); return 1; }
    if (eval(3,3,3,2,2) != 5) { printf("FAIL: full\n"); return 1; }
    if (eval(1,2,3,4,5) != 4) { printf("FAIL: straight\n"); return 1; }
    if (eval(3,3,3,4,5) != 3) { printf("FAIL: three\n"); return 1; }
    if (eval(2,2,4,4,6) != 2) { printf("FAIL: two pair\n"); return 1; }
    if (eval(2,2,3,4,5) != 1) { printf("FAIL: pair\n"); return 1; }
    if (eval(1,2,3,4,6) != 0) { printf("FAIL: high\n"); return 1; }

    dice[0] = 3; dice[1] = 3; dice[2] = 3; dice[3] = 2; dice[4] = 2;
    hand = 1; total = 0; result = false;
    score_hand();
    if (!result || total != 30) { printf("FAIL: score total=%d result=%d\n", total, result); return 1; }
    hand = 5;
    next_hand();
    if (!over) { printf("FAIL: no game over\n"); return 1; }

    printf("PASS dice: categories + score=%d\n", total);
    return 0;
}
