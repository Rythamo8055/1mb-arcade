#include <stdio.h>
#include <math.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 7331;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

#include "../src/kits/sport3d_kit.c"

static int fails;
static void ck(int cond, const char *what) {
    if (!cond) { printf("FAIL %s\n", what); fails++; }
}

int main(void) {
    Input none = { 0 };

    sport3d_kit_init(0);
    ck(mode == 0 && intro_t > 0 && score == 0 && !won && !over, "football init");
    ck(fabsf(f_px) < 0.01f && fabsf(f_pz - 6) < 0.01f && fabsf(f_bz) < 0.01f,
       "football layout");
    score = 2; intro_t = 0;
    f_bx = 1.9f; f_by = 1.4f; f_bz = -9.85f;
    f_vx = f_vy = f_vz = 0;
    sport3d_kit_update(none, 1.0f / 60.0f);
    ck(won && score == 3, "football goal/win");

    sport3d_kit_init(1);
    ck(mode == 1 && d_gate == 0 && d_z == 0 && fabsf(d_y - 2) < 0.01f && score == 0,
       "drone init");
    intro_t = 0; d_gate = 5; d_x = GX[5]; d_y = GY[5];
    d_z = GZ[5] - 0.01f; d_t = 10;
    sport3d_kit_update(none, 0.05f);
    ck(won && d_gate == 6 && score > 0, "drone gate/win");

    sport3d_kit_init(2);
    ck(mode == 2 && score == 0 && v_ai == 0 && v_bz > 0 && !won && !over, "court init");
    score = 4; intro_t = 0;
    v_bx = 4.2f; v_by = 0.1f; v_bz = -6;
    v_bvx = 0; v_bvy = -2; v_bvz = 0;
    sport3d_kit_update(none, 1.0f / 60.0f);
    ck(won && score == 5, "court point/win");

    sport3d_kit_init(3);
    ck(mode == 3 && r_left == 10 && r_got() == 0 && !r_active && score == 0, "ring init");
    intro_t = 0; r_left = 0; r_active = 1;
    r_x = RX[0]; r_y = 0; r_z = RZ[0]; r_vx = 0; r_vz = 0; r_vy = -1;
    sport3d_kit_update(none, 1.0f / 60.0f);
    ck(won && score == 100 && r_hit[0], "ring peg/win");

    sport3d_kit_init(4);
    ck(mode == 4 && b_phase == 0 && b_frame == 0 && b_left == 10 && score == 0, "bowling init");
    intro_t = 0; b_phase = 3; b_res = 0; b_left = 3; b_frame = 4; score = 0;
    sport3d_kit_update(none, 1.0f / 60.0f);
    ck(won && score == 70 && b_frame == 5, "bowling resolve/win");

    sport3d_kit_init(0);
    won = 1; score = 2;
    Input restart = { 0 }; restart.restart = true;
    sport3d_kit_update(restart, 1.0f / 60.0f);
    ck(!won && score == 0 && intro_t > 0, "restart");

    if (fails) return 1;
    printf("PASS sport3d: 5 modes init, football goal, drone gate, court point, ring peg, bowling frame, restart\n");
    return 0;
}
