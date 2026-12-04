#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 42; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/card_kit.c"
static bool two;
static Input p2;
bool core_two_player(void) { return two; }
Input core_p2_input(void) { return p2; }
#include "../src/kits/oldmaid_kit.c"
int main(void) {
    oldmaid_kit_init();
    count[0] = 2; hand[0][0] = 2; hand[0][1] = 15;
    remove_pairs(0);
    if (count[0] != 0) { printf("FAIL: pairs %d\n", count[0]); return 1; }
    printf("PASS oldmaid: pairs removed\n");
    return 0;
}
