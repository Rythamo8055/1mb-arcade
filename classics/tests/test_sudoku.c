#include <stdio.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }
static unsigned rng = 12345;
unsigned core_rnd(void) { rng = rng * 1103515245u + 12345u; return rng >> 8; }

#include "../src/kits/sudoku_kit.c"

static int tick(Input in) {
    sudoku_kit_update(in, 1.0f / 60.0f);
    return 0;
}

int main(void) {
    sudoku_kit_init();

    for (int r = 0; r < N; r++) {
        int seen = 0;
        for (int c = 0; c < N; c++) {
            int v = sol[r][c];
            if (v < 1 || v > 9) { printf("FAIL: bad solution value %d at %d,%d\n", v, r, c); return 1; }
            if (seen & (1 << v)) { printf("FAIL: row duplicate\n"); return 1; }
            seen |= 1 << v;
        }
    }
    for (int c = 0; c < N; c++) {
        int seen = 0;
        for (int r = 0; r < N; r++) seen |= 1 << sol[r][c];
        if (seen != 0x3FE) { printf("FAIL: column set\n"); return 1; }
    }
    if (filled != 33) { printf("FAIL: givens %d\n", filled); return 1; }

    // A digit in a blank cell updates the filled count and conflicts work.
    int br = -1, bc = -1;
    for (int r = 0; r < N && br < 0; r++) for (int c = 0; c < N; c++)
        if (!given[r][c] && sol[r][c] != 1) { br = r; bc = c; break; }
    selr = br; selc = bc;
    Input one = { 0 };
    one.one = true;
    int before = filled;
    tick(one);
    if (val[br][bc] != 1) { printf("FAIL: digit write %d\n", val[br][bc]); return 1; }
    if (filled != before + 1) { printf("FAIL: filled count %d -> %d\n", before, filled); return 1; }

    // Put a duplicate into another blank in the same row.
    int dup = -1;
    for (int c = 0; c < N; c++) if (c != bc && !given[br][c]) { dup = c; break; }
    if (dup < 0) { printf("FAIL: no duplicate partner\n"); return 1; }
    val[br][dup] = 1;
    if (!conflict(br, bc) || !conflict(br, dup)) { printf("FAIL: conflict not detected\n"); return 1; }

    // The hint repairs the selected cell.
    int h0 = hints;
    Input h = { 0 };
    h.h_key = true;
    tick(h);
    if (val[br][bc] != sol[br][bc]) { printf("FAIL: hint %d want %d\n", val[br][bc], sol[br][bc]); return 1; }
    if (hints != h0 - 1) { printf("FAIL: hint counter\n"); return 1; }

    // Fill the solution and solve.
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) val[r][c] = sol[r][c];
    check_win();
    if (!won) { printf("FAIL: solved board not detected\n"); return 1; }
    printf("PASS sudoku: givens=%d hints=%d winner=%d\n", 33, hints, won);
    return 0;
}
