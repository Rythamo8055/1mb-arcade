#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 616;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/borrow_kit.c"
static void tick(Input in) { borrow_kit_update(in, 1.0f / 60.0f); }
int main(void) {
    borrow_kit_init();
    if (presence != 100 || possession != -1) { printf("FAIL borrow init\n"); return 1; }
    start_t = 0;
    px = objs[0].x; py = objs[0].y;
    Input go = { 0 }; go.confirm = true;
    tick(go);
    if (possession != 0) { printf("FAIL borrow possession\n"); return 1; }
    float x0 = px;
    Input right = { 0 }; right.right = true;
    tick(right);
    if (px <= x0) { printf("FAIL borrow object move\n"); return 1; }
    px = 318; py = 62; go.confirm = false; go.action = true;
    tick(go);
    if (!(memories & 1)) { printf("FAIL borrow lamp memory\n"); return 1; }
    // Possess the kettle, clock and chair and use each station.
    for (int i = 1; i < 4; i++) {
        go.action = false; go.confirm = true;
        // release current, then possess the next object
        tick(go);
        px = objs[i].x; py = objs[i].y;
        tick(go);
        if (possession != i) { printf("FAIL borrow possess %d\n", i); return 1; }
        if (i == 1) { px = 118; py = 92; }
        if (i == 2) { px = 420; py = 160; }
        if (i == 3) { px = 150; py = 228; }
        go.confirm = false; go.action = true;
        tick(go);
        if (!(memories & (1 << i))) { printf("FAIL borrow memory %d\n", i); return 1; }
    }
    go.action = false; go.confirm = true;
    tick(go);
    px = 240; py = 130;
    go.confirm = false; go.action = true;
    tick(go);
    if (!won) { printf("FAIL borrow mirror\n"); return 1; }
    borrow_kit_init(); start_t = 0;
    float p0 = presence;
    tick((Input){ 0 });
    if (presence >= p0) { printf("FAIL borrow presence drain\n"); return 1; }
    printf("PASS borrow: possession, four memories, mirror\n");
    return 0;
}
