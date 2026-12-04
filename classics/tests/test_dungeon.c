#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 11; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/dungeon_kit.c"
int main(void) {
    dungeon_kit_init();
    if (floor_no != 1 || hp != 10) { printf("FAIL: init\n"); return 1; }
    px = 11; py = 2;
    Input right = { 0 }; right.right_pressed = true;
    dungeon_kit_update(right, 1.0f / 60.0f);
    if (!has_key) { printf("FAIL: no key\n"); return 1; }
    px = 11; py = 6;
    dungeon_kit_update(right, 1.0f / 60.0f);
    if (floor_no != 2) { printf("FAIL: floor %d\n", floor_no); return 1; }
    printf("PASS dungeon: floor=%d key=%d\n", floor_no, has_key);
    return 0;
}
