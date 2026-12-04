#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
bool IsKeyDown(int key) { (void)key; return false; }
static unsigned rng = 774;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/deepsix_kit.c"
int main(void) {
    deepsix_kit_init(); intro_t = 0;
    float o0 = oxygen;
    deepsix_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (oxygen >= o0) { printf("FAIL deepsix air\n"); return 1; }
    for (int i = 0; i < 3; i++) {
        px = core_x[i]; pz = core_z[i];
        deepsix_kit_update((Input){ 0 }, 1.0f / 60.0f);
    }
    if (cores != 3) { printf("FAIL deepsix cores=%d\n", cores); return 1; }
    px = 0; pz = -8.5f;
    deepsix_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) { printf("FAIL deepsix exit\n"); return 1; }
    printf("PASS deepsix: air, cores, exit\n");
    return 0;
}
