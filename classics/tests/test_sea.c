#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 99;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/sea_kit.c"

int main(void) {
    sea_kit_init();
    int own_cells = 0, enemy_cells = 0;
    for (int x = 0; x < W; x++) for (int y = 0; y < H; y++) {
        if (own[x][y]) own_cells++;
        if (enemy[x][y]) enemy_cells++;
    }
    if (own_cells != 17 || enemy_cells != 17) { printf("FAIL: fleet cells %d/%d\n", own_cells, enemy_cells); return 1; }

    for (int x = 0; x < W; x++) for (int y = 0; y < H; y++)
        fire(enemy, enemy_shot, enemy_hits, &enemy_alive, x, y);
    if (enemy_alive != 0) { printf("FAIL: enemy ships left %d\n", enemy_alive); return 1; }

    int before = own_alive;
    int x, y;
    if (!cpu_pick(&x, &y)) { printf("FAIL: cpu no target\n"); return 1; }
    fire(own, own_shot, own_hits, &own_alive, x, y);
    if (own_shot[x][y] == 0) { printf("FAIL: cpu shot not recorded\n"); return 1; }

    printf("PASS sea: fleets=%d/%d enemy_alive=%d own=%d\n", own_cells, enemy_cells, enemy_alive, before);
    return 0;
}
