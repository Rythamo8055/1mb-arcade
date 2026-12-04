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
#include "../src/kits/memory_kit.c"
int main(void) {
    memory_kit_init();
    ids[0] = 0; ids[1] = 13; matched[0] = matched[1] = 0;
    flip(0); flip(1);
    memory_kit_update((Input){ 0 }, 1.0f);
    if (!matched[0] || !matched[1] || score[0] != 1) { printf("FAIL: memory match\n"); return 1; }
    printf("PASS memory: score=%d\n", score[0]);
    return 0;
}
