#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 2025;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/nonogram_kit.c"

int main(void) {
    nonogram_kit_init();
    if (total < 18 || total > 82) { printf("FAIL: total %d\n", total); return 1; }
    int clue_sum = 0;
    for (int y = 0; y < N; y++) for (int k = 0; k < row_n[y]; k++) clue_sum += row_clue[y][k];
    if (clue_sum != total) { printf("FAIL: row clue sum %d != %d\n", clue_sum, total); return 1; }
    clue_sum = 0;
    for (int x = 0; x < N; x++) for (int k = 0; k < col_n[x]; k++) clue_sum += col_clue[x][k];
    if (clue_sum != total) { printf("FAIL: col clue sum %d\n", clue_sum); return 1; }

    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++)
        state[y][x] = sol[y][x] ? 1 : 0;
    if (!check_win()) { printf("FAIL: solution not win\n"); return 1; }

    printf("PASS nonogram: total=%d\n", total);
    return 0;
}
