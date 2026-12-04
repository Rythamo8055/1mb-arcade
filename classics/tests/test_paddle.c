#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float amount) { (void)amount; }
static unsigned rng = 21;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
float core_clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static bool two;
static Input p2;
bool core_two_player(void) { return two; }
Input core_p2_input(void) { return p2; }
#include "../src/kits/paddle_kit.c"

int main(void) {
    PaddleConfig cfg = { 15, 190, 165 };
    paddle_kit_init(&cfg);
    two = true;
    float y0 = py[0], y1 = py[1];
    Input in = { 0 };
    in.down = true;
    p2 = (Input){ 0 };
    p2.up = true;
    paddle_kit_update(in, 0.1f);
    if (py[0] <= y0 || py[1] >= y1) {
        printf("FAIL: 2p paddles p1 %.1f->%.1f p2 %.1f->%.1f\n", y0, py[0], y1, py[1]);
        return 1;
    }
    two = false;
    printf("PASS paddle: 2p controls\n");
    return 0;
}
