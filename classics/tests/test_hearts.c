#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 8181;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/card_kit.c"
#include "../src/kits/hearts_kit.c"

int main(void) {
    hearts_kit_init();
    if (counts[0] != 13 || counts[1] != 13 || counts[2] != 13 || counts[3] != 13) {
        printf("FAIL: deal counts\n"); return 1;
    }
    bool seen[52] = { 0 };
    for (int p = 0; p < 4; p++) for (int i = 0; i < 13; i++) {
        int id = hands[p][i];
        if (id < 0 || id >= 52 || seen[id]) { printf("FAIL: duplicate card %d\n", id); return 1; }
        seen[id] = true;
    }
    int legal0 = 0;
    for (int i = 0; i < counts[0]; i++) if (legal(0, i)) legal0++;
    if (!legal0) { printf("FAIL: no opening legal card\n"); return 1; }

    int guard = 0;
    while (!over && guard < 80) {
        int p = turn;
        int idx = ai_choose(p);
        if (idx < 0 || idx >= counts[p] || !legal(p, idx)) {
            printf("FAIL: illegal ai p=%d idx=%d\n", p, idx); return 1;
        }
        play(p, idx);
        guard++;
    }
    if (!over || tricks != 13) { printf("FAIL: hand not finished tricks=%d over=%d\n", tricks, over); return 1; }
    int sum = points[0] + points[1] + points[2] + points[3];
    if (sum != 26 && sum != 78) { printf("FAIL: points sum %d\n", sum); return 1; }
    if (counts[0] || counts[1] || counts[2] || counts[3]) { printf("FAIL: cards left\n"); return 1; }

    printf("PASS hearts: tricks=%d points=%d/%d/%d/%d win=%d\n", tricks,
           points[0], points[1], points[2], points[3], won);
    return 0;
}
