#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 90210;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/combat3d_kit.c"

static int fail(const char *why) { printf("FAIL combat3d: %s\n", why); return 1; }

int main(void) {
    int stalkers = 0;
    for (int m = 0; m < 5; m++) {
        combat3d_kit_init(m);
        if (mode != m) return fail("mode select");
        if (health != 100 || obj_hp != 100) return fail("starting stats");
        if (over || won) return fail("starts ended");
        if (intro_t <= 0) return fail("no opening overlay");
        if (m == 1 || m == 4) {
            for (int i = 0; i < 3; i++) if (lamps[i].on) return fail("lamp pre-lit");
            if (obj_hit != 0) return fail("objective pre-done");
        }
        if (m == 4) {
            stalkers = 0;
            for (int i = 0; i < FMAX; i++) if (foes[i].alive && foes[i].type == 9) stalkers++;
            if (stalkers != 1) return fail("stalker missing");
        }
        if (m == 2 && drone_x > -8.0f) return fail("drone start");
    }
    combat3d_kit_init(99);
    if (mode != 0) return fail("mode clamp");

    // ASHFALL: shoot a husk, defend the brazier, survive.
    combat3d_kit_init(0);
    intro_t = 0;
    for (int i = 0; i < FMAX; i++) foes[i].alive = false;
    Foe *f = spawn_foe(0, px + cosf(yaw) * 4.0f, pz + sinf(yaw) * 4.0f, 1);
    if (!f) return fail("spawn husk");
    Input fire = { 0 }; fire.action = true;
    fire_cd = 0;
    combat3d_kit_update(fire, 1.0f / 60.0f);
    if (f->alive) return fail("husk shot");
    combat3d_kit_init(0);
    intro_t = 0;
    for (int i = 0; i < FMAX; i++) foes[i].alive = false;
    f = spawn_foe(0, 1.0f, 0, 1);
    if (!f) return fail("spawn brazier husk");
    f->fire = 0;
    obj_hp = 100;
    combat3d_kit_update((Input){ 0 }, 0.1f);
    if (obj_hp >= 100) return fail("brazier damage");
    combat3d_kit_init(0);
    intro_t = 0; game_t = 75.0f; obj_hp = 100;
    combat3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) return fail("ashfall survive");

    // TIDE BREAK: shoot a valve, then reach the open gate.
    combat3d_kit_init(1);
    intro_t = 0;
    for (int i = 0; i < FMAX; i++) foes[i].alive = false;
    px = 0; pz = 0; yaw = 0; fire_cd = 0;
    lamps[0] = (Lamp){ 4.2f, 0, 0 };
    combat3d_kit_update(fire, 1.0f / 60.0f);
    if (!lamps[0].on || obj_hit != 1) return fail("valve shot");
    lamps[1].on = lamps[2].on = 1;
    obj_hit = 3; exit_open = 1;
    px = 0; pz = -10.8f;
    combat3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) return fail("tide exit");

    // STATIC SAINT: railgun one-shot, then drone reaching the gate.
    combat3d_kit_init(2);
    intro_t = 0;
    for (int i = 0; i < FMAX; i++) foes[i].alive = false;
    px = 0; pz = 0; yaw = 0; fire_cd = 0;
    f = spawn_foe(0, 4.0f, 0, 4);
    if (!f) return fail("spawn escort foe");
    combat3d_kit_update(fire, 1.0f / 60.0f);
    if (f->alive) return fail("railgun shot");
    for (int i = 0; i < FMAX; i++) foes[i].alive = false;
    drone_x = 10.45f; obj_hp = 100;
    combat3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) return fail("drone gate");

    // GLASS WARDEN: crystal takes orb damage, then survives the timer.
    combat3d_kit_init(3);
    intro_t = 0;
    for (int i = 0; i < FMAX; i++) foes[i].alive = false;
    orbs[0] = (Orb){ 0, 1.25f, 0, 0, 0, 1.0f, 9.0f, 1 };
    obj_hp = 100;
    combat3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (obj_hp >= 100) return fail("crystal orb damage");
    obj_hp = 100; game_t = 70.0f;
    combat3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) return fail("glass survive");

    // LAST LAMP: ENTER lights a lamp, shooting repels, gate wins.
    combat3d_kit_init(4);
    intro_t = 0;
    for (int i = 0; i < FMAX; i++) foes[i].alive = false;
    px = -8; pz = 7;
    Input use = { 0 }; use.confirm = true;
    combat3d_kit_update(use, 1.0f / 60.0f);
    if (!lamps[0].on || obj_hit != 1) return fail("lamp interact");
    combat3d_kit_init(4);
    intro_t = 0;
    for (int i = 0; i < FMAX; i++) foes[i].alive = false;
    px = 0; pz = 0; yaw = 0; fire_cd = 0; repel_t = 0;
    f = spawn_foe(9, 4.0f, 0, 999);
    if (!f) return fail("spawn stalker");
    combat3d_kit_update(fire, 1.0f / 60.0f);
    if (repel_t <= 0) return fail("stalker repel");
    combat3d_kit_init(4);
    intro_t = 0;
    for (int i = 0; i < FMAX; i++) foes[i].alive = false;
    lamps[0].on = lamps[1].on = lamps[2].on = 1;
    obj_hit = 3; exit_open = 1;
    px = 0; pz = -9.8f;
    combat3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) return fail("last lamp exit");

    // Loss paths: object destruction and player death.
    combat3d_kit_init(0);
    intro_t = 0; obj_hp = 0;
    combat3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!over) return fail("brazier loss");
    combat3d_kit_init(3);
    intro_t = 0; health = 0;
    combat3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!over) return fail("warden death");

    Input restart = { 0 }; restart.restart = true;
    combat3d_kit_update(restart, 1.0f / 60.0f);
    if (over || health != 100 || intro_t <= 0) return fail("restart");

    printf("PASS combat3d: 5 modes, shooting, orb damage, escorts, lamps, wins\n");
    return 0;
}
