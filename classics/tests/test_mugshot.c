#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 818;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/mugshot_kit.c"
static void tick(Input in) { mugshot_kit_update(in, 1.0f / 60.0f); }
int main(void) {
    mugshot_kit_init();
    if (round_i != 0 || score != 0 || phase != 0) { printf("FAIL mugshot init\n"); return 1; }
    start_t = 0;
    Input next = { 0 }; next.one = true;
    int e0 = cur[1];
    tick(next);
    if (cur[1] == e0) { printf("FAIL mugshot eye key\n"); return 1; }
    for (int r = 0; r < 6; r++) {
        for (int i = 0; i < 4; i++) cur[i] = targets[r][i];
        Input snap = { 0 }; snap.action = true;
        tick(snap);
        if (matched != 4) { printf("FAIL mugshot match %d\n", r); return 1; }
        for (int w = 0; w < 120; w++) tick((Input){ 0 });
    }
    if (!won || score != 600) { printf("FAIL mugshot finish won=%d score=%d\n", won, score); return 1; }
    printf("PASS mugshot: face controls, six shots, keeper\n");
    return 0;
}
