#include <stdio.h>
#include <string.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }
static unsigned rng = 98765;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

#include "../src/kits/gem_kit.c"

int main(void) {
    gem_kit_init();
    bool mark[N][N];
    if (find_matches(mark)) { printf("FAIL: initial board has matches\n"); return 1; }
    if (moves != 30) { printf("FAIL: moves %d\n", moves); return 1; }

    // A known row clears and scores.
    memset(board, 0, sizeof board);
    board[0][0] = board[0][1] = board[0][2] = 3;
    if (!find_matches(mark) || !mark[0][1]) { printf("FAIL: row match\n"); return 1; }
    resolve();
    if (score <= 0) { printf("FAIL: no score after clear\n"); return 1; }
    if (find_matches(mark)) { printf("FAIL: matches remain after resolve\n"); return 1; }

    // Find a legal adjacent swap and play it.
    gem_kit_init();
    int sx = -1, sy = -1, tx = -1, ty = -1;
    for (int y = 0; y < N && sx < 0; y++) for (int x = 0; x < N - 1; x++) {
        unsigned char backup[N][N];
        memcpy(backup, board, sizeof board);
        bool ok = swap_if_match(x, y, x + 1, y);
        memcpy(board, backup, sizeof board);
        if (ok) { sx = x; sy = y; tx = x + 1; ty = y; break; }
    }
    if (sx < 0) { printf("FAIL: no legal swap found\n"); return 1; }
    selected = true; selx = sx; sely = sy; curx = tx; cury = ty;
    int m0 = moves, s0 = score;
    try_swap(tx, ty);
    if (moves != m0 - 1) { printf("FAIL: move not consumed %d -> %d\n", m0, moves); return 1; }
    if (score <= s0) { printf("FAIL: swap did not score\n"); return 1; }
    if (find_matches(mark)) { printf("FAIL: swap left matches\n"); return 1; }

    printf("PASS gem: score=%d moves=%d\n", score, moves);
    return 0;
}
