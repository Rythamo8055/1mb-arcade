#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 9147u;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/hero3d_kit.c"

static int fail(const char *s) { printf("FAIL hero3d: %s\n", s); return 1; }

int main(void) {
    for (int m = 0; m < 5; m++) {
        hero3d_kit_init(m);
        intro_t = 0;
        if (mode != m) return fail("mode select");
        if (health != 100.0f || over || won) return fail("base invariants");
    }

    hero3d_kit_init(0); intro_t = 0;
    if (bulbs[0] != 2 || bulbs[1] != 2 || bulbs[2] != 2) return fail("moss bulbs");
    hero3d_kit_init(1); intro_t = 0;
    if (timer != 90.0f || delivered != 0 || carried) return fail("courier start");
    hero3d_kit_init(2); intro_t = 0;
    if (rover_hp != 100 || rover_z != 5.0f) return fail("tow start");
    hero3d_kit_init(3); intro_t = 0;
    if (enemy_hp != 30 || health != 100.0f) return fail("duel start");
    hero3d_kit_init(4); intro_t = 0;
    if (timer != 80.0f || seeds_got != 0 || nodes != 0) return fail("orchard start");

    // Moss Knight: slash each nearest bulb until the boss is pruned.
    hero3d_kit_init(0); intro_t = 0;
    Input fire = { 0 }; fire.action = true;
    for (int i = 0; i < 12 && !won; i++) {
        for (int b = 0; b < 3; b++) if (bulbs[b] > 0) {
            px = bx(b); pz = bz(b);
            break;
        }
        atk_cd = 0;
        hero3d_kit_update(fire, 1.0f / 60.0f);
    }
    if (!won) return fail("moss win");

    // Tin Courier: pick up one parcel, then deliver all three.
    hero3d_kit_init(1); intro_t = 0;
    px = -7.5f; pz = 5.8f;
    Input use = { 0 }; use.confirm = true;
    hero3d_kit_update(use, 1.0f / 60.0f);
    if (!carried) return fail("parcel pickup");
    for (int i = 0; i < 3; i++) {
        px = -7.5f; pz = 5.8f;
        hero3d_kit_update(use, 1.0f / 60.0f);
        if (!carried) return fail("parcel reload");
        px = pad_x(delivered); pz = pad_z(delivered);
        hero3d_kit_update(use, 1.0f / 60.0f);
    }
    if (!won || delivered != 3) return fail("courier win");

    // Dune Tow: towing moves the rover, and the gate completes the run.
    hero3d_kit_init(2); intro_t = 0;
    float z0 = rover_z;
    px = rover_x; pz = rover_z + 1.5f;
    hero3d_kit_update((Input){ 0 }, 0.5f);
    if (rover_z >= z0) return fail("rover tow");
    rover_z = -12.4f; px = rover_x; pz = rover_z + 1.2f;
    hero3d_kit_update((Input){ 0 }, 0.1f);
    if (!won) return fail("tow win");

    // Crown of Rust: three hits drop the rival mech.
    hero3d_kit_init(3); intro_t = 0;
    enemy_hp = 20;
    for (int i = 0; i < 4 && !won; i++) {
        atk_cd = 0;
        hero3d_kit_update(fire, 1.0f / 60.0f);
    }
    if (!won || enemy_hp != 0) return fail("duel win");

    // Orchard 9: collect a seed, then touch all three repair nodes.
    hero3d_kit_init(4); intro_t = 0;
    px = seed_xs[0]; pz = seed_zs[0];
    hero3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!seed_got[0] || seeds_got != 1) return fail("seed collect");
    seeds_got = 5;
    for (int i = 0; i < 3; i++) {
        px = node_x(i); pz = node_z(i);
        hero3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
        if (nodes != i + 1) return fail("node repair");
    }
    if (!won) return fail("orchard win");

    printf("PASS hero3d: 5 modes, slash, deliveries, tow, duel, repairs\n");
    return 0;
}
