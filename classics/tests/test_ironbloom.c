#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
bool IsKeyDown(int key) { (void)key; return false; }
static unsigned rng = 663;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/ironbloom_kit.c"
int main(void) {
    ironbloom_kit_init(); intro_t = 0;
    Input fire = { 0 }; fire.action = true;
    ironbloom_kit_update(fire, 1.0f / 60.0f);
    if (bulbs[0] != 3) { printf("FAIL ironbloom shot\n"); return 1; }
    for (int i = 0; i < 12 && !won; i++) {
        fire_cd = 0;
        ironbloom_kit_update(fire, 0.25f);
    }
    if (!won) { printf("FAIL ironbloom win %d %d %d\n", bulbs[0], bulbs[1], bulbs[2]); return 1; }
    ironbloom_kit_init(); intro_t = 0; health = 100; hurt_t = 0;
    seeds[0] = (Seed){ px, pz, 0, 0, 1.0f };
    ironbloom_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (health >= 100) { printf("FAIL ironbloom seed\n"); return 1; }
    printf("PASS ironbloom: shots, bulbs, seed, win\n");
    return 0;
}
