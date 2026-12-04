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
#include "../src/kits/mancala_kit.c"
int main(void) {
    mancala_kit_init();
    int before = cup[0];
    sow(0);
    if (cup[0] == before) { printf("FAIL: sow\n"); return 1; }

    mancala_kit_init();
    two = true; turn = 1;
    Input click = { 0 };
    click.mouse_left = true;
    click.mouse_gx = 340; click.mouse_gy = 100; // rightmost P2 pit is cup 7
    mancala_kit_update(click, 1.0f / 60.0f);
    if (cup[7] != 0 || cup[8] != 5) { printf("FAIL: P2 pit map cup7=%d cup8=%d\n", cup[7], cup[8]); return 1; }
    mancala_kit_init();
    for (int i = 0; i < 6; i++) cup[i] = 0;
    for (int i = 7; i < 13; i++) cup[i] = 0;
    cup[7] = 3; cup[13] = 0;
    finish();
    if (cup[13] != 3 || !over || won) { printf("FAIL: mancala finish %d/%d\n", cup[13], won); return 1; }

    printf("PASS mancala: sow + P2 pit=7 + finish\n");
    return 0;
}
