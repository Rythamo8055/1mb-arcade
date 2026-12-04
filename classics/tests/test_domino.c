#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 42; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static bool two;
static Input p2;
bool core_two_player(void) { return two; }
Input core_p2_input(void) { return p2; }
#include "../src/kits/domino_kit.c"
int main(void) {
    domino_kit_init();
    if (chain_n != 1) { printf("FAIL: domino lead chain=%d\n", chain_n); return 1; }
    int before = count[0];
    chain_n = 0; left = right = -1; turn = 0;
    int t = hand[0][0];
    play(0, 0);
    if (chain_n != 1 || count[0] != before - 1 ||
        (left != ta[t] && left != tb[t]) || (right != ta[t] && right != tb[t])) {
        printf("FAIL: domino chain=%d count=%d\n", chain_n, count[0]);
        return 1;
    }
    printf("PASS domino: lead=%d chain=%d\n", t, chain_n);
    return 0;
}
