#include <stdio.h>
#include <math.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 774;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

#include "../src/kits/puzzle3d_kit.c"

static Input confirm_key(void) { Input in = { 0 }; in.confirm = true; return in; }
static Input action_key(void) { Input in = { 0 }; in.action = true; return in; }
static void tick(Input in) { puzzle3d_kit_update(in, 1.0f / 60.0f); }

int main(void) {
    // 0 ROOM 404: wrong plate resets, three ordered plates, exit.
    puzzle3d_kit_init(0); intro_t = 0;
    px = plate_x[1]; pz = plate_z[1];
    tick(confirm_key());
    if (progress != 0 || plate_hit[1]) { printf("FAIL room404 reset\n"); return 1; }
    for (int i = 0; i < 3; i++) {
        px = plate_x[i]; pz = plate_z[i];
        tick(confirm_key());
    }
    if (progress != 3) { printf("FAIL room404 plates=%d\n", progress); return 1; }
    px = 0; pz = -room_d + 2.0f;
    tick((Input){ 0 });
    if (!won) { printf("FAIL room404 exit\n"); return 1; }

    // 1 SALT MACHINE: wrong valve resets, ordered valves fill tank, exit.
    puzzle3d_kit_init(1); intro_t = 0;
    int wrong = (valve_order[0] + 1) % 3;
    px = valve_x[wrong]; pz = valve_z[wrong];
    tick(confirm_key());
    if (valve_step != 0) { printf("FAIL salt reset\n"); return 1; }
    for (int i = 0; i < 3; i++) {
        int v = valve_order[i];
        px = valve_x[v]; pz = valve_z[v];
        tick(confirm_key());
    }
    if (valve_step != 3 || progress != 3) { printf("FAIL salt valves=%d\n", valve_step); return 1; }
    px = 0; pz = -room_d + 2.0f;
    tick((Input){ 0 });
    if (!won) { printf("FAIL salt exit\n"); return 1; }

    // 2 LIGHTWELL: rotate near a mirror, then align all three receivers.
    puzzle3d_kit_init(2); intro_t = 0;
    int a0 = mir_ang[0];
    float y0 = yaw;
    px = mir_x[0]; pz = mir_z[0];
    Input rot = { 0 }; rot.right_pressed = true;
    tick(rot);
    if (mir_ang[0] == a0) { printf("FAIL lightwell rotate\n"); return 1; }
    if (fabsf(yaw - y0) > 0.0001f) { printf("FAIL lightwell turn leaked\n"); return 1; }
    for (int i = 0; i < 3; i++) mir_ang[i] = mir_tgt[i];
    tick((Input){ 0 });
    if (!won || mir_lit[0] + mir_lit[1] + mir_lit[2] != 3) {
        printf("FAIL lightwell beams=%d\n", progress); return 1;
    }

    // 3 DEEP ARCHIVE: scan four glyphs and leave by the north door.
    puzzle3d_kit_init(3); intro_t = 0;
    for (int i = 0; i < 4; i++) {
        px = glyph_x[i]; pz = glyph_z[i];
        tick(confirm_key());
    }
    if (progress != 4) { printf("FAIL archive glyphs=%d\n", progress); return 1; }
    px = 0; pz = room_d - 2.0f;
    tick((Input){ 0 });
    if (!won) { printf("FAIL archive exit\n"); return 1; }

    // 4 TINY GIANT: pads change size, low door obeys size, keys obey reach, exit.
    puzzle3d_kit_init(4); intro_t = 0;
    px = pad_x[0]; pz = pad_z[0];
    tick(action_key());
    if (pscale < 1.9f) { printf("FAIL tinygiant grow\n"); return 1; }
    if (!blocked(0, 0)) { printf("FAIL tinygiant giant fits low door\n"); return 1; }
    px = pad_x[1]; pz = pad_z[1];
    tick(action_key());
    if (pscale > 0.6f) { printf("FAIL tinygiant shrink\n"); return 1; }
    if (blocked(0, 0)) { printf("FAIL tinygiant tiny blocked by door\n"); return 1; }
    px = pad_x[0]; pz = pad_z[0];
    tick(action_key());
    for (int i = 1; i < 3; i++) {
        px = key_x[i]; pz = key_z[i];
        tick(confirm_key());
    }
    px = pad_x[1]; pz = pad_z[1];
    tick(action_key());
    px = key_x[0]; pz = key_z[0];
    tick(confirm_key());
    if (progress != 3) { printf("FAIL tinygiant keys=%d\n", progress); return 1; }
    px = 0; pz = -room_d + 2.0f;
    tick((Input){ 0 });
    if (!won) { printf("FAIL tinygiant exit\n"); return 1; }

    printf("PASS puzzle3d: room404 reset+plates+exit, salt reset+valves+exit, lightwell rotate+beams, archive glyphs+exit, tinygiant scale+door+keys+exit\n");
    return 0;
}
