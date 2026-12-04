#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
bool IsKeyDown(int key) { (void)key; return false; }
static unsigned rng = 885;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/skyline_kit.c"
int main(void) {
    skyline_kit_init(); intro_t = 0;
    Input jump = { 0 }; jump.action = true;
    skyline_kit_update(jump, 1.0f / 60.0f);
    if (on_ground || vy <= 0) { printf("FAIL skyline jump\n"); return 1; }
    for (int i = 0; i < 3; i++) {
        px = shards[i].x; pz = shards[i].z; py = shards[i].y - 0.8f;
        on_ground = 1;
        skyline_kit_update((Input){ 0 }, 1.0f / 60.0f);
    }
    if (shards_got != 3) { printf("FAIL skyline shards=%d\n", shards_got); return 1; }
    px = 8; pz = -8; py = 4.0f; on_ground = 1;
    skyline_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) { printf("FAIL skyline exit\n"); return 1; }
    printf("PASS skyline: jump, shards, exit\n");
    return 0;
}
