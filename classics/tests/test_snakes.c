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
#include "../src/kits/snakes_kit.c"
int main(void) {
    snakes_kit_init();
    roll();
    if (pos[0] == 0) { printf("FAIL: no move\n"); return 1; }
    printf("PASS snakes: pos=%d turn=%d\n", pos[0], turn);
    return 0;
}
