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
#include "../src/kits/morris_kit.c"
int main(void) {
    morris_kit_init();
    pt[0] = pt[1] = pt[2] = 1;
    if (!mill(0, 1)) { printf("FAIL: mill\n"); return 1; }

    morris_kit_init();
    phase_move = true; turn = 1;
    pt[0] = pt[8] = pt[16] = 1;
    selected = 0;
    move_piece(5);
    if (pt[5] != 1 || pt[0] != 0) { printf("FAIL: flying move\n"); return 1; }

    morris_kit_init();
    phase_move = true; turn = 2; remove_mode = true;
    pt[0] = pt[1] = pt[2] = pt[8] = 1;
    remove_piece(0);
    if (pt[0] != 1) { printf("FAIL: removed from mill\n"); return 1; }
    remove_piece(8);
    if (pt[8] != 0) { printf("FAIL: legal removal\n"); return 1; }

    printf("PASS morris: mill/flight/mill-protection\n");
    return 0;
}
