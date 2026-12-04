#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static unsigned rng = 4; unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/rhythm_kit.c"
int main(void) {
    rhythm_kit_init();
    notes[0].t = now + 0.05f; notes[0].lane = 0; notes[0].state = 0;
    Input in = { 0 }; in.one = true;
    rhythm_kit_update(in, 1.0f / 60.0f);
    if (notes[0].state != 1 || score <= 0) { printf("FAIL: hit state=%d score=%d\n", notes[0].state, score); return 1; }
    printf("PASS rhythm: score=%d combo=%d\n", score, combo);
    return 0;
}
