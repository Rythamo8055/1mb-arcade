#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 31415;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/card_kit.c"
#include "../src/kits/pyramid_kit.c"

static void click(float x, float y) {
    Input in = { 0 };
    in.mouse_left = true;
    in.mouse_gx = x;
    in.mouse_gy = y;
    pyramid_kit_update(in, 1.0f / 60.0f);
}

int main(void) {
    pyramid_kit_init();
    if (left != 28 || stock_n != 24 || waste_n != 0) { printf("FAIL: init\n"); return 1; }
    if (!visible(6, 0) || visible(0, 0)) { printf("FAIL: visibility\n"); return 1; }

    pyr[6][0] = 0;  // A
    pyr[6][1] = 11; // Q
    select_pyr(6, 0);
    select_pyr(6, 1);
    if (left != 26) { printf("FAIL: pair left=%d\n", left); return 1; }

    pyr[6][2] = 12; // K
    select_pyr(6, 2);
    if (left != 25) { printf("FAIL: king left=%d\n", left); return 1; }

    click(400, 210);
    if (stock_n != 23 || waste_n != 1) { printf("FAIL: stock %d waste %d\n", stock_n, waste_n); return 1; }

    stock_n = 0; waste_n = 3; waste[0] = waste[1] = waste[2] = 5; redealt = false;
    click(400, 210);
    if (stock_n != 3 || waste_n != 0 || !redealt) { printf("FAIL: redeal %d %d %d\n", stock_n, waste_n, redealt); return 1; }

    pyr[6][3] = 12; left = 1;
    select_pyr(6, 3);
    if (!over || !won) { printf("FAIL: clear over=%d won=%d\n", over, won); return 1; }

    printf("PASS pyramid: left=%d stock=%d\n", left, stock_n);
    return 0;
}
