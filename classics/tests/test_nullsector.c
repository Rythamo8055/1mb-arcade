#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
bool IsKeyDown(int key) { (void)key; return false; }
static unsigned rng = 441;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/nullsector_kit.c"
int main(void) {
    nullsector_kit_init();
    intro_t = 0; phase = 1; start_wave(1);
    int f = -1;
    for (int i = 0; i < 14; i++) if (foes[i].alive) { f = i; break; }
    if (f < 0) { printf("FAIL nullsector wave\n"); return 1; }
    foes[f].x = px + cosf(yaw) * 4; foes[f].z = pz + sinf(yaw) * 4; foes[f].hp = 1;
    ammo = 10; Input fire = { 0 }; fire.action = true;
    nullsector_kit_update(fire, 1.0f / 60.0f);
    if (foes[f].alive || kills < 1) { printf("FAIL nullsector shot\n"); return 1; }
    orbs[0] = (Orb){ px, 1.15f, pz, 0, 0, 1.0f };
    health = 100; hurt_t = 0;
    nullsector_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (health >= 100) { printf("FAIL nullsector orb\n"); return 1; }
    wave = 5; phase = 1; for (int i = 0; i < 14; i++) foes[i].alive = false;
    nullsector_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) { printf("FAIL nullsector win\n"); return 1; }
    printf("PASS nullsector: wave, shot, orb, win\n");
    return 0;
}
