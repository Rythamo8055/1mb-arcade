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
#include "../src/kits/tictactoe_kit.c"
int main(void) {
    tictactoe_kit_init();
    place(0); place(3); place(1); place(4); place(2);
    if (!over || !won) { printf("FAIL: tic win over=%d won=%d\n", over, won); return 1; }
    printf("PASS tictactoe: P1 row\n");
    return 0;
}
