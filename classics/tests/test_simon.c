#include <stdio.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }
static unsigned rng = 777;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

#include "../src/kits/simon_kit.c"

static Input pad_in(int p) {
    Input in = { 0 };
    if (p == 0) in.up_pressed = true;
    else if (p == 1) in.right_pressed = true;
    else if (p == 2) in.down_pressed = true;
    else in.left_pressed = true;
    return in;
}

static void advance(float dt) {
    for (int i = 0; i < 30 && phase == 0; i++) simon_kit_update((Input){ 0 }, dt);
}

int main(void) {
    simon_kit_init();
    if (phase != 0 || len != 1 || round_no != 1) { printf("FAIL: init\n"); return 1; }
    advance(0.2f);
    if (phase != 1) { printf("FAIL: playback did not finish phase=%d\n", phase); return 1; }

    int first = seq[0];
    simon_kit_update(pad_in(first), 1.0f / 60.0f);
    if (phase != 0 || round_no != 2 || len != 2) {
        printf("FAIL: correct pad phase=%d round=%d len=%d\n", phase, round_no, len);
        return 1;
    }
    if (best != 1) { printf("FAIL: best %d\n", best); return 1; }

    advance(0.2f);
    if (phase != 1) { printf("FAIL: second playback phase=%d\n", phase); return 1; }
    int wrong = (seq[0] + 1) % 4;
    simon_kit_update(pad_in(wrong), 1.0f / 60.0f);
    if (phase != 2) { printf("FAIL: wrong pad not failed phase=%d\n", phase); return 1; }

    Input again = { 0 };
    again.confirm = true;
    simon_kit_update(again, 1.0f / 60.0f);
    if (phase != 0 || round_no != 1 || best != 1) { printf("FAIL: restart\n"); return 1; }

    printf("PASS simon: len=%d best=%d\n", len, best);
    return 0;
}
