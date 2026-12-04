#include "dream3d_kit.h"
#include "threed.h"
#include "rlgl.h"
#include <math.h>

static T3Pack pack;
static int mode, won;
static float intro, anim;

static const char *const d_title[5] = {
    "MOTH MUSEUM", "PAPER MOON", "TAPE LOOP", "SMALL GOD", "THE LAST WINDOW"
};
static const char *const d_sub[5] = {
    "light three exhibits. avoid lamps.",
    "turn the paper world. fold three times.",
    "a twenty second room. rewind mistakes.",
    "a tiny planet waits for a hand.",
    "three windows. room, road, river."
};

static const char *const d_end[5] = {
    "THE MUSEUM GLOWS", "THE MOON UNFOLDS", "THE TAPE ENDS",
    "THE BIOME BREATHES", "THE WINDOW OPENS"
};


static void ensure_pack(void) { t3_pack_load(&pack, 4); }
static Camera3D look(Vector3 p, Vector3 t, float f) {
    Camera3D c = { 0 };
    c.position = p; c.target = t; c.up = (Vector3){ 0, 1, 0 };
    c.fovy = f; c.projection = CAMERA_PERSPECTIVE;
    return c;
}
static Vector3 vmul(Vector3 a, float s) { return (Vector3){ a.x * s, a.y * s, a.z * s }; }
static Vector3 vadd(Vector3 a, Vector3 b) { return (Vector3){ a.x + b.x, a.y + b.y, a.z + b.z }; }

/* MOTH MUSEUM */
static float moth_x, moth_z, moth_dash, moth_inv;
static int moth_lit;
static const float moth_ex[3][2] = { { -6, 3 }, { 0, -3 }, { 6, -8 } };
static const float moth_lamp[3][2] = { { -5, 6 }, { 4, 1 }, { -3, -5 } };

static void moth_reset(void) {
    moth_x = 0; moth_z = 7; moth_dash = 0; moth_inv = 0;
    moth_lit = 0;
}
static int moth_count(void) {
    return (moth_lit & 1) + ((moth_lit >> 1) & 1) + ((moth_lit >> 2) & 1);
}
static void moth_update(Input in, float dt) {
    if (moth_inv > 0) moth_inv -= dt;
    if (moth_dash > 0) moth_dash -= dt;
    if (in.action && moth_dash <= 0) {
        moth_dash = 0.22f; moth_inv = 0.55f;
        c_sfx(SFX_MOVE);
    }
    int ax = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    int az = (in.up ? -1 : 0) + (in.down ? 1 : 0);
    float sp = moth_dash > 0 ? 15.0f : 6.5f;
    if (moth_dash > 0) moth_z = t3_clamp(moth_z - 10.0f * dt, -10.4f, 10.4f);
    moth_x = t3_clamp(moth_x + ax * sp * dt, -10.0f, 10.0f);
    moth_z = t3_clamp(moth_z + az * sp * dt, -10.4f, 10.4f);
    for (int i = 0; i < 3; i++) {
        if ((moth_lit & (1 << i)) || t3_dist2(moth_x, moth_z, moth_ex[i][0], moth_ex[i][1]) > 4.84f)
            continue;
        moth_lit |= 1 << i;
        c_sfx(SFX_LEVEL); c_shake(1.2f);
    }
    if (moth_inv <= 0) for (int i = 0; i < 3; i++) {
        if (t3_dist2(moth_x, moth_z, moth_lamp[i][0], moth_lamp[i][1]) > 1.56f) continue;
        moth_inv = 1.6f; moth_x = 0; moth_z = 7;
        c_shake(3.0f); c_sfx(SFX_ERROR);
        break;
    }
    if (moth_lit == 7 && moth_z < -9.4f) { won = 1; c_sfx(SFX_LEVEL); }
}

/* PAPER MOON */
static float pm_rot;
static int pm_folds;
static const float pm_seg[3] = { 2.0f, 0.5f, 3.6f };

static void pm_reset(void) { pm_rot = 0; pm_folds = 0; }
static void pm_update(Input in, float dt) {
    int ax = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    pm_rot += ax * 2.2f * dt;
    if (pm_rot > T3_PI) pm_rot -= T3_PI * 2.0f;
    if (pm_rot < -T3_PI) pm_rot += T3_PI * 2.0f;
    if (pm_folds >= 3) {
        if (in.confirm) { won = 1; c_sfx(SFX_SELECT); }
        return;
    }
    if (!in.action) return;
    if (fabsf(t3_angle_diff(pm_rot + pm_seg[pm_folds], 0)) > 0.22f) {
        c_sfx(SFX_ERROR); c_shake(1.4f);
        return;
    }
    pm_folds++; pm_rot = 0;
    c_sfx(SFX_LEVEL); c_shake(1.0f);
}

/* TAPE LOOP */
static float tl_x, tl_z, tl_clock, tl_freeze, tl_hsample;
static int tl_tapes, tl_hi, tl_hc;
static float tl_hx[32], tl_hz[32];
static const float tl_sp[3][2] = { { -5, -7 }, { 5, -1 }, { 3, 6 } };

static void tl_reset(void) {
    tl_x = 0; tl_z = 6.5f;
    tl_clock = 0; tl_freeze = 0; tl_hsample = 0;
    tl_tapes = 0; tl_hi = 0; tl_hc = 0;
}
static float tl_beam_z(int i) {
    return i == 0 ? -3.0f + 4.0f * sinf(tl_clock * 1.1f)
                  : 2.0f + 3.0f * sinf(tl_clock * 0.7f + 1.5f);
}
static void tl_beam_x(int i, float *a, float *b) {
    if (i == 0) { *a = -7.0f; *b = 3.6f; }
    else { *a = -3.6f; *b = 7.0f; }
}
static void tl_update(Input in, float dt) {
    if (in.action && tl_hc > 2) {
        int back = tl_hc > 20 ? 20 : tl_hc - 1;
        int idx = (tl_hi - 1 - back + 64) % 32;
        tl_x = tl_hx[idx]; tl_z = tl_hz[idx];
        tl_freeze = 0;
        c_sfx(SFX_TICK);
    } else if (tl_freeze > 0) {
        if (in.action) { tl_x = 0; tl_z = 6.5f; tl_freeze = 0; }
        else return;
    }
    int ax = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    int az = (in.up ? -1 : 0) + (in.down ? 1 : 0);
    if (ax || az) {
        float l = sqrtf((float)(ax * ax + az * az));
        tl_x = t3_clamp(tl_x + ax / l * 5.4f * dt, -7.1f, 7.1f);
        tl_z = t3_clamp(tl_z + az / l * 5.4f * dt, -11.0f, 6.8f);
    }
    tl_hsample -= dt;
    if (tl_hsample <= 0) {
        tl_hsample = 0.1f;
        tl_hx[tl_hi] = tl_x; tl_hz[tl_hi] = tl_z;
        tl_hi = (tl_hi + 1) % 32;
        if (tl_hc < 32) tl_hc++;
    }
    for (int i = 0; i < 3; i++) {
        if ((tl_tapes & (1 << i)) || t3_dist2(tl_x, tl_z, tl_sp[i][0], tl_sp[i][1]) > 1.32f)
            continue;
        tl_tapes |= 1 << i;
        c_sfx(SFX_COIN);
    }
    for (int i = 0; i < 2; i++) {
        float a, b;
        tl_beam_x(i, &a, &b);
        if (fabsf(tl_z - tl_beam_z(i)) < 0.42f && tl_x > a && tl_x < b) {
            tl_freeze = 1;
            c_shake(2.4f); c_sfx(SFX_HIT);
            break;
        }
    }
    if (t3_dist2(tl_x, tl_z, 0, -10.2f) < 2.25f && tl_tapes == 7) {
        won = 1;
        c_sfx(SFX_LEVEL);
    }
    tl_clock += dt;
    if (tl_clock >= 20.0f) {
        tl_clock -= 20.0f;
        tl_x = 0; tl_z = 6.5f; tl_freeze = 0;
        c_shake(1.5f); c_sfx(SFX_TICK);
    }
}

/* SMALL GOD */
#define SG_R 4.2f
static float sg_lon, sg_lat;
static int sg_biome;
static const float sg_sp[4][2] = {
    { -0.7f, 0.35f }, { 0.1f, -0.3f }, { 0.8f, 0.55f }, { 0.3f, 0.85f }
};
static const float sgp[4][3] = {
    { -2.554f, 1.447f, 3.032f }, { 0.402f, -1.247f, 4.011f },
    { 2.581f, 2.206f, 2.507f }, { 0.823f, 3.171f, 2.661f }
};
static const float sgn[4][3] = {
    { -0.605f, 0.343f, 0.718f }, { 0.095f, -0.296f, 0.951f },
    { 0.612f, 0.523f, 0.594f }, { 0.195f, 0.751f, 0.631f }
};

static void god_reset(void) { sg_lon = 0.2f; sg_lat = 0.1f; sg_biome = 0; }
static Vector3 sg_n(float lon, float lat) {
    float cl = cosf(lat);
    return (Vector3){ cl * sinf(lon), sinf(lat), cl * cosf(lon) };
}

static void god_update(Input in, float dt) {
    int ax = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    int ay = (in.up ? 1 : 0) - (in.down ? 1 : 0);
    sg_lon += ax * 1.2f * dt;
    if (sg_lon > T3_PI) sg_lon -= T3_PI * 2.0f;
    if (sg_lon < -T3_PI) sg_lon += T3_PI * 2.0f;
    sg_lat = t3_clamp(sg_lat + ay * 1.0f * dt, -0.9f, 0.9f);
    if (!in.confirm) return;
    Vector3 pn = sg_n(sg_lon, sg_lat);
    int hit = -1, end = sg_biome == 7 ? 4 : 3;
    float best = 0.975f;
    for (int i = 0; i < end; i++) {
        if (i < 3 && (sg_biome & (1 << i))) continue;
        Vector3 sn = sg_n(sg_sp[i][0], sg_sp[i][1]);
        float d = pn.x * sn.x + pn.y * sn.y + pn.z * sn.z;
        if (d > best) { best = d; hit = i; }
    }
    if (hit < 0) return;
    if (hit == 3) { won = 1; c_sfx(SFX_LEVEL); return; }
    sg_biome |= 1 << hit;
    c_sfx(SFX_CONFIRM); c_shake(1.2f);
}

/* THE LAST WINDOW */
static float lw_yaw, lw_pitch, lw_win_t;
static int lw_seq, lw_aim;
static const float lw_win[3][3] = {
    { -7.2f, 2.3f, -1.0f }, { 7.2f, 2.3f, -1.0f }, { 0, 2.4f, -8.0f }
};
static const int lw_order[3] = { 1, 2, 0 };
static const char *const lw_name[3] = { "RIVER", "ROOM", "ROAD" };

static void lw_reset(void) {
    lw_yaw = 0; lw_pitch = 0; lw_win_t = 0; lw_seq = 0; lw_aim = -1;
}
static int lw_chosen(int i) {
    for (int k = 0; k < lw_seq; k++) if (lw_order[k] == i) return 1;
    return 0;
}
static void lw_update(Input in, float dt) {
    if (lw_seq >= 3) {
        lw_win_t -= dt;
        if (lw_win_t <= 0) { won = 1; c_sfx(SFX_LEVEL); }
        return;
    }
    int ax = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    int ay = (in.up ? 1 : 0) - (in.down ? 1 : 0);
    lw_yaw += ax * 1.8f * dt;
    if (lw_yaw > T3_PI) lw_yaw -= T3_PI * 2.0f;
    if (lw_yaw < -T3_PI) lw_yaw += T3_PI * 2.0f;
    lw_pitch = t3_clamp(lw_pitch + ay * 1.3f * dt, -1.05f, 1.05f);
    Vector3 eye = { 0, 1.7f, 5.6f };
    Vector3 fwd = { sinf(lw_yaw) * cosf(lw_pitch), sinf(lw_pitch),
                    -cosf(lw_yaw) * cosf(lw_pitch) };
    lw_aim = -1;
    float best = 0.96f;
    for (int i = 0; i < 3; i++) {
        float dx = lw_win[i][0] - eye.x, dy = lw_win[i][1] - eye.y, dz = lw_win[i][2] - eye.z;
        float d = (fwd.x * dx + fwd.y * dy + fwd.z * dz) / sqrtf(dx * dx + dy * dy + dz * dz);
        if (d > best) { best = d; lw_aim = i; }
    }
    if (!in.confirm) return;
    if (lw_aim < 0) return;
    if (lw_aim != lw_order[lw_seq]) {
        lw_seq = 0;
        c_sfx(SFX_ERROR); c_shake(2.0f);
        return;
    }
    lw_seq++;
    c_sfx(SFX_CONFIRM); c_shake(1.0f);
    if (lw_seq == 3) lw_win_t = 0.9f;
}

/* shared drawing */
static const char *hud_line(void) {
    if (mode == 0) return TextFormat("MOTH MUSEUM   LIT %d/3", moth_count());
    if (mode == 1) return TextFormat("PAPER MOON   FOLDS %d/3", pm_folds);
    if (mode == 2) return TextFormat("TAPE LOOP   TAPES %d/3", tl_tapes);
    if (mode == 3) return TextFormat("SMALL GOD   BIOME %d/3",
        (sg_biome & 1) + ((sg_biome >> 1) & 1) + ((sg_biome >> 2) & 1));
    return TextFormat("THE LAST WINDOW   MEMORY %d/3", lw_seq);
}
static void topbar(void) {
    c_rect(0, 0, SCREEN_W, 18, P_PLUM);
    c_text_scale(hud_line(), 4, 5, 1, P_CREAM);
}
static void cue(void) {
    if (mode == 1)
        c_text_center_scale(pm_folds >= 3 ? "ENTER THE MOON" :
            fabsf(t3_angle_diff(pm_rot + pm_seg[pm_folds], 0)) < 0.22f ?
            "ALIGNED - SPACE" : "TURN THE WORLD",
            240, 252, 1, P_LAVENDER);
    else if (mode == 2 && tl_freeze > 0)
        c_text_center_scale("SPACE REWIND", 240, 252, 1, P_ROSE);
    else if (mode == 3 && sg_biome == 7)
        c_text_center_scale("ENTER: BLOOM", 240, 252, 1, P_BUTTER);
    else if (mode == 4 && lw_seq < 3 && lw_aim >= 0)
        c_text_center_scale(TextFormat("ENTER: %s", lw_name[lw_aim]), 240, 200, 1, P_BUTTER);
}
static void overlay(void) {
    if (intro <= 0 && !won) return;
    int start = intro > 0;
    const char *t = start ? d_title[mode] : d_end[mode];
    const char *s = start ? d_sub[mode] : "A memory lets go.";
    const char *h = start ? "ARROWS MOVE   SPACE ACT   ENTER CONFIRM" : "R TO RETURN";
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    c_text_center(t, 240, 66, 24, start ? P_CREAM : P_BUTTER);
    c_text_center(s, 240, 102, 8, P_LAVENDER);
    c_text_center(h, 240, start ? 148 : 170, 8, P_CREAM2);
    if (start) c_text_center("SPACE BEGIN", 240, 178, 12, P_BUTTER);
}
static void shell(float w, float d, float h, Color c) {
    t3_box(pack.tex[2], -w * 0.5f, 0, 0, 0.5f, h, d, 3, c);
    t3_box(pack.tex[2], w * 0.5f, 0, 0, 0.5f, h, d, 3, c);
    t3_box(pack.tex[2], 0, 0, -d * 0.5f, w, h, 0.5f, 3, c);
    t3_box(pack.tex[2], 0, 0, d * 0.5f, w, h, 0.5f, 3, c);
}

/* display: moth */
static void moth_draw(void) {
    ensure_pack();
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    BeginMode3D(look((Vector3){ moth_x * 0.5f, 4.2f, moth_z + 4.2f },
                     (Vector3){ moth_x, 2.3f, moth_z - 4.0f }, 68));
    t3_floor(pack.tex[2], 0, 0, 25, 23, 3.0f, P_PLUM2);
    shell(24.6f, 22.8f, 7, P_PLUM2);
    for (int i = 0; i < 3; i++) {
        int on = moth_lit & (1 << i);
        t3_box(pack.tex[2], moth_ex[i][0], 0, moth_ex[i][1], 1.4f, 2.0f, 1.4f, 1.5f,
               on ? P_BUTTER : P_LAVENDER);
    }
    for (int i = 0; i < 3; i++)
        DrawSphere((Vector3){ moth_lamp[i][0], 3.4f, moth_lamp[i][1] }, 0.3f, P_BUTTER);
    t3_box(pack.tex[0], 0, 0, -11.0f, 4.2f, 5.0f, 0.4f, 1,
           moth_lit == 7 ? P_BUTTER : P_PLUM2);
    Vector3 m = { moth_x, 2.55f + sinf(anim * 4.0f) * 0.12f, moth_z };
    float flap = sinf(anim * 18.0f) * 0.45f;
    DrawSphere(m, 0.3f, P_CREAM);
    DrawTriangle3D(m, (Vector3){ m.x - 1.2f, m.y + 0.7f + flap, m.z + 0.15f },
                   (Vector3){ m.x - 0.35f, m.y - 0.3f, m.z - 0.4f }, P_CREAM2);
    DrawTriangle3D(m, (Vector3){ m.x + 0.35f, m.y - 0.3f, m.z - 0.4f },
                   (Vector3){ m.x + 1.2f, m.y + 0.7f + flap, m.z + 0.15f }, P_CREAM2);
    EndMode3D();
}

/* display: paper */
static void pm_draw(void) {
    ensure_pack();
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    BeginMode3D(look((Vector3){ sinf(anim * 0.15f) * 1.4f, 5.5f, 10.5f },
                     (Vector3){ 0, 1.2f, -2.2f }, 60));
    DrawCylinder((Vector3){ 0, -0.1f, 0 }, 9.5f, 9.5f, 0.15f, 24, P_CREAM2);
    for (int i = 0; i < 3; i++) {
        float align = fabsf(t3_angle_diff(pm_rot + pm_seg[i], 0));
        rlPushMatrix();
        rlRotatef((pm_rot + pm_seg[i]) * 180.0f / T3_PI, 0, 1, 0);
        t3_box(pack.tex[2], 0, 0.06f, -4.2f, 1.5f, 0.14f, 6.6f, 1.5f,
               i == pm_folds ? (align < 0.22f ? P_BUTTER : P_LAVENDER) : P_CREAM2);
        rlPopMatrix();
    }
    t3_box(pack.tex[2], 0, 0, -8.5f, 3.4f, 4.2f, 0.4f, 1.2f, P_PLUM2);
    DrawSphere((Vector3){ 0, 2.4f, -8.25f }, 0.95f, P_BUTTER);
    float pz = pm_folds >= 3 ? -6.2f : -1.2f * pm_folds;
    DrawCube((Vector3){ 0, 0.55f, pz }, 0.5f, 0.35f, 0.75f, P_CREAM);
    DrawTriangle3D((Vector3){ 0, 0.7f, pz },
                   (Vector3){ -0.9f, 1.3f, pz + 0.25f },
                   (Vector3){ -0.25f, 0.95f, pz - 0.2f }, P_LAVENDER);
    DrawTriangle3D((Vector3){ 0, 0.7f, pz },
                   (Vector3){ 0.9f, 1.3f, pz + 0.25f },
                   (Vector3){ 0.25f, 0.95f, pz - 0.2f }, P_LAVENDER);
    EndMode3D();
}

/* display: tape */
static void tl_draw(void) {
    ensure_pack();
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    BeginMode3D(look((Vector3){ tl_x * 0.35f, 3.2f, tl_z + 4.8f },
                     (Vector3){ tl_x, 0.9f, tl_z - 3.0f }, 66));
    t3_floor(pack.tex[2], 0, 0, 16, 24, 3.0f, P_PLUM2);
    shell(15.9f, 23.9f, 6.2f, P_PLUM2);
    t3_box(pack.tex[2], 0, 0, -11.0f, 4.2f, 4.8f, 0.4f, 1,
           tl_tapes == 7 ? P_BUTTER : P_PLUM2);
    for (int i = 0; i < 3; i++) {
        if (tl_tapes & (1 << i)) continue;
        float x = tl_sp[i][0], z = tl_sp[i][1], b = sinf(anim * 2.0f + i) * 0.12f;
        DrawCube((Vector3){ x, 1.1f + b, z }, 0.9f, 0.5f, 0.55f, P_CREAM);
    }
    for (int i = 0; i < 2; i++) {
        float a, b;
        tl_beam_x(i, &a, &b);
        float bz = tl_beam_z(i);
        t3_box(pack.tex[2], (a + b) * 0.5f, 0.45f, bz, b - a, 0.28f, 0.14f, 1.2f, P_ROSE);
    }
    DrawCube((Vector3){ tl_x, 0.62f, tl_z }, 0.85f, 0.6f, 0.5f, P_LAVENDER);
    EndMode3D();
    c_rect(300, 24, 170, 5, P_PLUM2);
    c_rect(300, 24, 170 * (1.0f - tl_clock / 20.0f), 5, P_ROSE);
}

/* display: god */
static void god_draw(void) {
    ensure_pack();
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    Vector3 n = sg_n(sg_lon, sg_lat);
    Vector3 p = vmul(n, SG_R);
    BeginMode3D(look(vadd(p, vmul(n, 6.2f)), p, 56));
    DrawSphere((Vector3){ 0, 0, 0 }, SG_R, P_SAGE);
    for (int i = 0; i < 3; i++) {
        float x = sgp[i][0], y = sgp[i][1], z = sgp[i][2];
        float d = i == 0 ? 0.9f : i == 1 ? 0.1f : 0.35f;
        int on = sg_biome & (1 << i);
        if (!on)
            DrawSphere((Vector3){ x + sgn[i][0] * 0.3f, y + sgn[i][1] * 0.3f,
                                 z + sgn[i][2] * 0.3f }, 0.26f, P_BUTTER);
        else if (i == 2)
            DrawCube((Vector3){ x + sgn[2][0] * d, y + sgn[2][1] * d, z + sgn[2][2] * d },
                     0.58f, 0.58f, 0.58f, P_LAVENDER);
        else
            DrawSphere((Vector3){ x + sgn[i][0] * d, y + sgn[i][1] * d, z + sgn[i][2] * d },
                        i == 0 ? 0.6f : 0.58f, i == 0 ? P_SAGE : P_SKY);
    }
    t3_box(pack.tex[0], p.x, p.y, p.z, 1.0f, 0.08f, 1.0f, 1.0f, P_CREAM);
    if (sg_biome == 7)
        DrawSphere((Vector3){ sgp[3][0] + sgn[3][0] * 0.15f, sgp[3][1] + sgn[3][1] * 0.15f,
                               sgp[3][2] + sgn[3][2] * 0.15f },
                    0.45f + sinf(anim * 3.0f) * 0.07f, P_BUTTER);
    DrawSphere(vadd(p, vmul(n, 1.15f)), 0.35f, P_CREAM);
    DrawCube(vadd(p, vmul(n, 0.65f)), 0.46f, 0.65f, 0.4f, P_LAVENDER);
    EndMode3D();
}

/* display: last window */
static void lw_draw(void) {
    ensure_pack();
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    Vector3 eye = { 0, 1.7f, 5.6f };
    Vector3 fwd = { sinf(lw_yaw) * cosf(lw_pitch), sinf(lw_pitch),
                    -cosf(lw_yaw) * cosf(lw_pitch) };
    BeginMode3D(look(eye, vadd(eye, fwd), 70));
    t3_floor(pack.tex[2], 0, 0, 16, 18, 2.5f, P_PLUM2);
    shell(15.9f, 17.9f, 6, P_PLUM2);
    for (int i = 0; i < 3; i++) {
        float x = lw_win[i][0], y = lw_win[i][1], z = lw_win[i][2];
        Color fr = lw_chosen(i) ? P_BUTTER : P_PLUM2;
        Color pane = i == 0 ? P_SKY : i == 1 ? P_BUTTER : P_LAVENDER;
        if (i == 2) {
            t3_box(pack.tex[2], 0, y - 1.5f, z + 0.3f, 4.2f, 3.0f, 0.4f, 1.2f, fr);
            DrawCube((Vector3){ 0, y, z + 0.48f }, 3.4f, 2.2f, 0.06f, pane);
        } else {
            float sx = i == 0 ? -1.0f : 1.0f;
            t3_box(pack.tex[2], x - sx * 0.15f, y - 1.5f, z, 0.4f, 3.0f, 4.2f, 1.2f, fr);
            DrawCube((Vector3){ x - sx * 0.33f, y, z }, 0.06f, 2.2f, 3.4f, pane);
        }
    }
    t3_box(pack.tex[0], 0, 0, 8.6f, 4.0f, 4.8f, 0.4f, 1, lw_seq >= 3 ? P_BUTTER : P_PLUM2);
    EndMode3D();
    c_rect(SCREEN_W * 0.5f - 1, SCREEN_H * 0.5f - 1, 2, 2, P_CREAM);
}

/* public */
void dream3d_kit_init(int m) {
    mode = m < 0 ? 0 : m > 4 ? 4 : m;
    won = 0; intro = 3.0f; anim = 0;
    if (mode == 0) moth_reset();
    else if (mode == 1) pm_reset();
    else if (mode == 2) tl_reset();
    else if (mode == 3) god_reset();
    else lw_reset();
}

void dream3d_kit_update(Input in, float dt) {
    if (won) {
        if (in.restart || in.confirm || in.action) dream3d_kit_init(mode);
        return;
    }
    if (in.restart) { dream3d_kit_init(mode); return; }
    if (intro > 0) {
        intro -= dt;
        if (in.action || in.confirm) intro = 0;
        return;
    }
    anim += dt;
    if (mode == 0) moth_update(in, dt);
    else if (mode == 1) pm_update(in, dt);
    else if (mode == 2) tl_update(in, dt);
    else if (mode == 3) god_update(in, dt);
    else lw_update(in, dt);
}

void dream3d_kit_draw(void) {
    if (mode == 0) moth_draw();
    else if (mode == 1) pm_draw();
    else if (mode == 2) tl_draw();
    else if (mode == 3) god_draw();
    else lw_draw();
    topbar();
    cue();
    overlay();
}

const char *dream3d_kit_hud(void) { return hud_line(); }
