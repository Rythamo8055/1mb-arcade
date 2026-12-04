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
#include "../src/kits/dots_kit.c"
int main(void) {
    dots_kit_init();
    h[0][0] = h[1][0] = v[0][0] = 1;
    claim(1, 1, 0); // v[0][1], closes box 0,0
    if (!box[0][0] || score[0] != 1) { printf("FAIL: dot box box=%d score=%d\n", box[0][0], score[0]); return 1; }
    printf("PASS dots: box=%d score=%d\n", box[0][0], score[0]);
    return 0;
}
