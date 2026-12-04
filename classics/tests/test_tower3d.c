#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 7331;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/tower3d_kit.c"

int main(void) {
    for (int m = 0; m < 5; m++) {
        tower3d_kit_init(m);
        if (mode != m || intro_t <= 0 || over || won) {
            printf("FAIL tower3d init mode %d\n", m);
            return 1;
        }
    }

    tower3d_kit_init(0);
    intro_t = 0;
    if (a_hp != 100) { printf("FAIL antenna hp\n"); return 1; }
    memset(drones, 0, sizeof drones);
    a_aimx = 0; a_aimz = -4; a_cd = 0; a_hp = 100;
    drones[0] = (Drone){ 0, -4, 1.2f, 0.8f, 1, true };
    Input fire = { 0 }; fire.action = true;
    tower3d_kit_update(fire, 1.0f / 60.0f);
    if (drones[0].alive || score < 50) { printf("FAIL antenna shot\n"); return 1; }
    memset(drones, 0, sizeof drones);
    a_wave = 5; phase = 1;
    tower3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) { printf("FAIL antenna win\n"); return 1; }

    tower3d_kit_init(1);
    intro_t = 0;
    Input enter = { 0 }; enter.confirm = true;
    for (int i = 0; i < 3; i++) {
        gsel = i;
        tower3d_kit_update(enter, 1.0f / 60.0f);
    }
    if (gnt != 3 || phase != 1) { printf("FAIL garden build\n"); return 1; }
    time_left = 0.01f; g_tree = 36;
    tower3d_kit_update((Input){ 0 }, 0.02f);
    if (!won) { printf("FAIL garden win\n"); return 1; }

    tower3d_kit_init(2);
    intro_t = 0;
    for (int i = 0; i < 6; i++) tower3d_kit_update(enter, 1.0f / 60.0f);
    if (b_built != 6 || b_blocks != 0) { printf("FAIL bridge build\n"); return 1; }
    b_pz = -7.0f;
    tower3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) { printf("FAIL bridge win\n"); return 1; }

    tower3d_kit_init(3);
    intro_t = 0;
    sig_rot[0] = 0; sig_rot[1] = 0; sig_rot[2] = 1;
    tower3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (sig_hits != 3 || phase != 2) { printf("FAIL signal route\n"); return 1; }
    sig_px = sig_exit[0]; sig_pz = sig_exit[1];
    tower3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) { printf("FAIL signal exit\n"); return 1; }

    tower3d_kit_init(4);
    intro_t = 0;
    memset(fcrate, 0, sizeof fcrate);
    fcrate[0] = (Crate){ 5.0f, 0, true };
    fsel = 0; f_done = 5; f_lost = 0;
    jam_t = 0; jam_next = 999; time_left = 70;
    Input push = { 0 }; push.action = true;
    tower3d_kit_update(push, 1.0f / 60.0f);
    if (f_done != 6 || !won) { printf("FAIL foundry win\n"); return 1; }

    printf("PASS tower3d: init=5 antenna=shot+win garden=build+win bridge=build+exit signal=route+exit foundry=sort+win\n");
    return 0;
}
