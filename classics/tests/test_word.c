#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 123;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/word_kit.c"

static bool find_word(const char *w, int *x1, int *y1, int *x2, int *y2) {
    int len = (int)strlen(w);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            if (!dx && !dy) continue;
            int ex = x + dx * (len - 1), ey = y + dy * (len - 1);
            if (ex < 0 || ex >= W || ey < 0 || ey >= H) continue;
            bool ok = true;
            for (int i = 0; i < len; i++)
                if (grid[x + dx * i][y + dy * i] != w[i]) { ok = false; break; }
            if (ok) { *x1 = x; *y1 = y; *x2 = ex; *y2 = ey; return true; }
        }
    }
    return false;
}

int main(void) {
    word_kit_init();
    for (int i = 0; i < 6; i++) {
        int x1, y1, x2, y2;
        if (!find_word(words[i], &x1, &y1, &x2, &y2)) {
            printf("FAIL: word missing %s\n", words[i]);
            return 1;
        }
        int wi = -1;
        if (!line_word(x1, y1, x2, y2, &wi) || wi != i) {
            printf("FAIL: line_word %s wi=%d\n", words[i], wi);
            return 1;
        }
    }
    int wi = -1;
    if (line_word(0, 0, 1, 0, &wi)) { /* may be a real word, not an error */ }
    printf("PASS word: six words placed\n");
    return 0;
}
