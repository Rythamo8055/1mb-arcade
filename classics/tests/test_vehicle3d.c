#include <stdio.h>
#include <math.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 909;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/vehicle3d_kit.c"

static int fail(const char *s) { printf("FAIL vehicle3d: %s\n", s); return 1; }

int main(void) {
    Input in = { 0 };
    float x0;

    // 0 DUST RUN: steer, collision, shot, survive.
    vehicle3d_kit_init(0); intro_t = 0;
    x0 = px; in.right = true;
    vehicle3d_kit_update(in, 1.0f / 60.0f);
    if (px <= x0) return fail("dust steer");
    memset(obs, 0, sizeof obs);
    obs[0] = (Obs){ px, py, 1.0f, 0, 0, true, false };
    hp = 100; hurt_t = 0;
    vehicle3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (hp >= 100) return fail("dust collision");
    memset(obs, 0, sizeof obs);
    obs[0] = (Obs){ px, py, 6.0f, 0, 0, true, false };
    energy = 100; fire_cd = 0;
    Input fire = { 0 }; fire.action = true;
    vehicle3d_kit_update(fire, 1.0f / 60.0f);
    if (obs[0].alive) return fail("dust shot");
    timer = 0.005f; hp = 100;
    vehicle3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) return fail("dust win");

    // 1 HULL DIVER: steer, mine collision, survive.
    vehicle3d_kit_init(1); intro_t = 0;
    x0 = px; in.right = true;
    vehicle3d_kit_update(in, 1.0f / 60.0f);
    if (px <= x0) return fail("diver steer");
    memset(obs, 0, sizeof obs);
    obs[0] = (Obs){ px, py, 1.0f, 0, 0, true, false };
    hp = 100; hurt_t = 0;
    vehicle3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (hp > 95) return fail("diver mine");
    timer = 0.005f; hp = 100;
    vehicle3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) return fail("diver win");

    // 2 MAG LEV: lane switch, gate collision, survive.
    vehicle3d_kit_init(2); intro_t = 0;
    lane = 1; px = 0; x0 = px; in.right = true;
    vehicle3d_kit_update(in, 1.0f / 60.0f);
    if (lane != 2 || px <= x0) return fail("maglev switch");
    memset(obs, 0, sizeof obs);
    obs[0] = (Obs){ px, 0.9f, 1.0f, 0, 0, true, false };
    hp = 100; hurt_t = 0;
    vehicle3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (hp >= 100) return fail("maglev gate");
    timer = 0.005f; hp = 100;
    vehicle3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) return fail("maglev win");

    // 3 ORBIT SCOOP: orbit motion, debris scoop, six-chunk win.
    vehicle3d_kit_init(3); intro_t = 0;
    float a0 = orb_a; in.right = true;
    vehicle3d_kit_update(in, 1.0f / 60.0f);
    if (orb_a <= a0) return fail("orbit steer");
    memset(ast, 0, sizeof ast);
    memset(debris, 0, sizeof debris);
    debris[0] = (SpaceObj){ orb_a, 8, orb_y, 0, true };
    vehicle3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (chunks != 1) return fail("orbit scoop");
    chunks = 6;
    vehicle3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) return fail("orbit win");

    // 4 TOWER LIFT: ride up, grab, deliver, four-crate win.
    vehicle3d_kit_init(4); intro_t = 0;
    float y0 = lift_y; in.up = true;
    vehicle3d_kit_update(in, 1.0f / 60.0f);
    if (lift_y <= y0) return fail("lift ride");
    crates[0].y = lift_y;
    Input grab = { 0 }; grab.confirm = true;
    vehicle3d_kit_update(grab, 1.0f / 60.0f);
    if (carried != 0) return fail("lift grab");
    crates[0].ty = 6.0f; lift_y = 6.0f;
    vehicle3d_kit_update(grab, 1.0f / 60.0f);
    if (deliv != 1 || carried != -1) return fail("lift deliver");
    deliv = 4;
    vehicle3d_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (!won) return fail("lift win");

    printf("PASS vehicle3d: five modes steer, collide, scoop and win\n");
    return 0;
}
