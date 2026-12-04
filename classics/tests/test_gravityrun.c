#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
bool IsKeyDown(int key) { (void)key; return false; }
static unsigned rng = 552;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/gravityrun_kit.c"
int main(void) {
    gravityrun_kit_init(); intro_t = 0;
    float x0 = px; Input right = { 0 }; right.right = true;
    gravityrun_kit_update(right, 1.0f / 60.0f);
    if (px <= x0) { printf("FAIL gravity steer\n"); return 1; }
    memset(obs, 0, sizeof obs);
    obs[0] = (Obs){ px, py, 1.0f, 0, true, false };
    health = 100; hurt_t = 0;
    gravityrun_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (health >= 100) { printf("FAIL gravity hit\n"); return 1; }
    memset(obs, 0, sizeof obs);
    obs[0] = (Obs){ px, py, 5.0f, 0, true, false };
    energy = 100; fire_cd = 0;
    Input fire = { 0 }; fire.action = true;
    gravityrun_kit_update(fire, 1.0f / 60.0f);
    if (obs[0].alive) { printf("FAIL gravity shot\n"); return 1; }
    timer = 0.01f;
    gravityrun_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) { printf("FAIL gravity win\n"); return 1; }
    printf("PASS gravityrun: steer, hit, shot, win\n");
    return 0;
}
