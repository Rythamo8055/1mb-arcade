#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 909;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/dream3d_kit.c"

static void tick(Input in) { dream3d_kit_update(in, 1.0f / 60.0f); }
static int fail(const char *s) { printf("FAIL dream3d %s\n", s); return 1; }

int main(void) {
    for (int m = 0; m < 5; m++) {
        dream3d_kit_init(m);
        if (mode != m || won || intro <= 0) return fail("init");
    }

    dream3d_kit_init(0); intro = 0;
    moth_x = moth_ex[0][0]; moth_z = moth_ex[0][1];
    tick((Input){ 0 });
    if (!(moth_lit & 1)) return fail("exhibit");
    moth_lit = 7; moth_x = 0; moth_z = -10.2f;
    tick((Input){ 0 });
    if (!won) return fail("museum exit");

    dream3d_kit_init(0); intro = 0;
    moth_x = moth_lamp[0][0]; moth_z = moth_lamp[0][1];
    tick((Input){ 0 });
    if (moth_x != 0 || moth_z != 7) return fail("lamp");

    dream3d_kit_init(1); intro = 0;
    Input act = { 0 }; act.action = true;
    for (int i = 0; i < 3; i++) {
        pm_rot = -pm_seg[i];
        tick(act);
        if (pm_folds != i + 1) return fail("fold");
    }
    Input go = { 0 }; go.confirm = true;
    tick(go);
    if (!won) return fail("moon door");

    dream3d_kit_init(2); intro = 0;
    for (int i = 0; i < 70; i++) tick((Input){ 0 });
    tl_x = 6; tl_z = 0;
    tick(act);
    if (tl_x > 0.01f) return fail("rewind");
    dream3d_kit_init(2); intro = 0;
    for (int i = 0; i < 3; i++) {
        tl_x = tl_sp[i][0]; tl_z = tl_sp[i][1];
        tick((Input){ 0 });
    }
    if (tl_tapes != 7) return fail("tapes");
    tl_x = 0; tl_z = -10.2f;
    tick((Input){ 0 });
    if (!won) return fail("tape exit");

    dream3d_kit_init(3); intro = 0;
    go.action = false;
    for (int i = 0; i < 3; i++) {
        sg_lon = sg_sp[i][0]; sg_lat = sg_sp[i][1];
        tick(go);
        if (!(sg_biome & (1 << i))) return fail("terraform");
    }
    sg_lon = sg_sp[3][0]; sg_lat = sg_sp[3][1];
    tick(go);
    if (!won) return fail("biome");

    dream3d_kit_init(4); intro = 0;
    go.action = false; go.confirm = true;
    lw_yaw = 0.83f; lw_pitch = 0.06f; tick(go);
    if (lw_seq != 1) return fail("room memory");
    lw_yaw = 0; lw_pitch = 0.05f; tick(go);
    if (lw_seq != 2) return fail("road memory");
    lw_yaw = -0.83f; lw_pitch = 0.06f; tick(go);
    if (lw_seq != 3) return fail("river memory");
    lw_win_t = 0.001f;
    tick((Input){ 0 });
    if (!won) return fail("window exit");

    printf("PASS dream3d: museum, three folds, rewind, biome, memories\n");
    return 0;
}
