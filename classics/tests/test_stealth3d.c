#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 913;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/stealth3d_kit.c"

static int check_invariants(int m) {
    stealth3d_kit_init(m);
    intro_t = 0;
    if (mode != m || out || got || alert != 0 || sneak) return 0;
    if (nfoe != (m == 2 ? 3 : 1)) return 0;
    if (CFG.need != (m == 2 ? 1 : 3)) return 0;
    if (m == 4 && temp < 70) return 0;
    if (solid(px, pz, PR)) return 0;
    for (int i = 0; i < 3; i++) {
        if (hide_x[i] < -9 || hide_x[i] > 9 || hide_z[i] < -9 || hide_z[i] > 9) return 0;
        if (solid(hide_x[i], hide_z[i], PR)) return 0;
        if (m == 2) continue;
        if (solid(item_x[i], item_z[i], PR)) return 0;
    }
    for (int i = 0; i < 4; i++) {
        if (CFG.rt[i][0] < -9 || CFG.rt[i][0] > 9 || CFG.rt[i][1] < -9 || CFG.rt[i][1] > 9) return 0;
        if (solid(CFG.rt[i][0], CFG.rt[i][1], 0.2f)) return 0;
    }
    if (m != 4 && solid(exit_x, exit_z, PR)) return 0;
    for (int i = 0; i < nfoe; i++)
        if (en_x[i] < -9 || en_x[i] > 9 || en_z[i] < -9 || en_z[i] > 9) return 0;
    return 1;
}

static int run_objective(int m) {
    stealth3d_kit_init(m);
    intro_t = 0;
    en_x[0] = -50; en_z[0] = -50;
    if (m == 4) temp = 78;
    Input pick = { 0 };
    pick.confirm = true;
    for (int i = 0; i < 3; i++) {
        px = item_x[i]; pz = item_z[i]; alert = 0;
        stealth3d_kit_update(pick, 1.0f / 60.0f);
        if (!igot[i] || got != i + 1) return 0;
    }
    if (m == 4) return out == 1 && got == 3;
    px = exit_x; pz = exit_z; alert = 0;
    stealth3d_kit_update(pick, 1.0f / 60.0f);
    return out == 1;
}

int main(void) {
    for (int m = 0; m < 5; m++)
        if (!check_invariants(m)) { printf("FAIL stealth3d invariants mode %d\n", m); return 1; }

    stealth3d_kit_init(0); intro_t = 0;
    px = -2.57f; pz = 4.55f; alert = 0;
    en_x[0] = 0; en_z[0] = 3.0f; wp = 1;
    en_yaw[0] = atan2f(pz - en_z[0], px - en_x[0]);
    stealth3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (alert <= 0) { printf("FAIL stealth3d vision cone\n"); return 1; }

    stealth3d_kit_init(2); intro_t = 0;
    en_x[0] = px; en_z[0] = pz;
    stealth3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (out != 2) { printf("FAIL stealth3d creature catch\n"); return 1; }

    stealth3d_kit_init(2); intro_t = 0;
    Input lure = { 0 }; lure.action = true;
    stealth3d_kit_update(lure, 1.0f / 60.0f);
    if (noise_t <= 0 || cd <= 0) { printf("FAIL stealth3d distraction\n"); return 1; }

    stealth3d_kit_init(1); intro_t = 0;
    Input crouch = { 0 }; crouch.hold = true;
    stealth3d_kit_update(crouch, 1.0f / 60.0f);
    if (!sneak) { printf("FAIL stealth3d sneak on\n"); return 1; }
    stealth3d_kit_update(crouch, 1.0f / 60.0f);
    if (sneak) { printf("FAIL stealth3d sneak off\n"); return 1; }

    if (!run_objective(0) || !run_objective(1) || !run_objective(3) || !run_objective(4)) {
        printf("FAIL stealth3d objective\n"); return 1;
    }

    stealth3d_kit_init(2); intro_t = 0;
    px = exit_x; pz = exit_z;
    Input activate = { 0 }; activate.confirm = true;
    stealth3d_kit_update(activate, 1.0f / 60.0f);
    if (out != 1 || got != 1) { printf("FAIL stealth3d antenna\n"); return 1; }

    stealth3d_kit_init(4); intro_t = 0; temp = 0.01f;
    stealth3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (out != 2 || temp != 0) { printf("FAIL stealth3d freeze\n"); return 1; }

    printf("PASS stealth3d: modes 0-4, vision, catch, lure, sneak, objectives, antenna, freeze\n");
    return 0;
}
