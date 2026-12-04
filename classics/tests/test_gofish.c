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
#include "../src/kits/gofish_kit.c"
int main(void) {
    gofish_kit_init();
    count[0] = count[1] = 1; hand[0][0] = 3; hand[1][0] = 3;
    books[0] = books[1] = 0; deck_n = 0;
    ask(0, 3);
    if (count[0] != 2 || count[1] != 0) { printf("FAIL: ask %d/%d\n", count[0], count[1]); return 1; }
    gofish_kit_init();
    deck_n = 0; count[0] = count[1] = 1; books[0] = 2; books[1] = 1;
    gofish_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!over || !won) { printf("FAIL: stock end over=%d won=%d\n", over, won); return 1; }
    printf("PASS gofish: hand=%d stock-end\n", count[0]);
    return 0;
}
