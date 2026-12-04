#include "sport3d_kit.h"
#include "threed.h"
#include <stdio.h>
#include <string.h>

#define V(x, y, z) ((Vector3){ (x), (y), (z) })

static T3Pack pack;
static int mode, over, won, score;
static float intro_t, msg_t, anim;
static char msg[40];

static const char *NM[5] = {
    "ZERO-G FOOTBALL", "DRONE DERBY", "SPLASH COURT", "RING TOSS", "BOWLING 3D"
};
static const char *CT[5] = {
    "ARROWS MOVE   SPACE KICK", "ARROWS STEER   SPACE BOOST",
    "LEFT/RIGHT MOVE   UP JUMP   SPACE HIT", "ARROWS AIM   SPACE THROW",
    "ARROWS AIM/SPIN   HOLD SPACE   RELEASE"
};
static const char *EN[5] = {
    "FIRST TO THREE", "SIX GATES CLEARED", "FIRST TO FIVE", "TEN THROWS DONE",
    "FIVE FRAMES DONE"
};

static void say(const char *s, float t) { snprintf(msg, sizeof msg, "%s", s); msg_t = t; }
static Camera3D cam(Vector3 p, Vector3 t, float f) {
    Camera3D c = { 0 };
    c.position = p; c.target = t; c.up = V(0, 1, 0);
    c.fovy = f; c.projection = CAMERA_PERSPECTIVE; return c;
}
static void guy(float x, float y, float z, Color b, Color h) {
    DrawCapsule(V(x, y + 0.25f, z), V(x, y + 0.9f, z), 0.2f, 4, 6, b);
    DrawSphere(V(x, y + 1.12f, z), 0.22f, h);
}
static void ball3d(float x, float y, float z, float r, Color c) {
    DrawSphere(V(x, y, z), r, c);
}
static void ring3d(float x, float y, float z, float r, Color c) {
    for (int i = 0; i < 16; i++) {
        float a = (float)i * T3_PI / 8.0f, b = a + T3_PI / 8.0f;
        DrawLine3D(V(x + cosf(a) * r, y, z + sinf(a) * r),
                   V(x + cosf(b) * r, y, z + sinf(b) * r), c);
    }
}

/* ---- 0: zero-g football ---- */
static float f_px, f_py, f_pz, f_bx, f_by, f_bz, f_vx, f_vy, f_vz;
static void f_setup(void) {
    f_px = f_bx = f_bz = 0; f_py = f_by = 1.8f; f_pz = 6;
    f_vx = f_vy = f_vz = 0;
}
static void f_update(Input in, float dt) {
    float mx = (float)((in.right ? 1 : 0) - (in.left ? 1 : 0));
    float mz = (float)((in.down ? 1 : 0) - (in.up ? 1 : 0));
    f_px = t3_clamp(f_px + mx * 5.0f * dt, -5.2f, 5.2f);
    f_pz = t3_clamp(f_pz + mz * 4.0f * dt, -8.5f, 8.5f);
    f_py = 1.15f + sinf(anim * 2.2f) * 0.12f;
    float dx = f_bx - f_px, dy = f_by - f_py, dz = f_bz - f_pz;
    if (in.action && dx * dx + dy * dy + dz * dz < 5.8f) {
        float l = sqrtf(dx * dx + dy * dy + dz * dz) + 0.01f;
        f_vx = dx / l * 7.0f + mx * 2.0f; f_vy = dy / l * 2.0f - 0.35f;
        f_vz = -fabsf(dz / l * 7.0f) - 5.0f; c_sfx(SFX_HIT);
    }
    f_bx += f_vx * dt; f_by += f_vy * dt; f_bz += f_vz * dt;
    if (f_bx < -5.8f || f_bx > 5.8f) { f_bx = t3_clamp(f_bx, -5.8f, 5.8f); f_vx *= -0.8f; }
    if (f_by < 0.45f || f_by > 4.0f) { f_by = t3_clamp(f_by, 0.45f, 4.0f); f_vy *= -0.8f; }
    if (f_bz < -9.7f) {
        if (fabsf(f_bx) < 2.2f && f_by < 2.8f) {
            score++; c_sfx(SFX_SCORE); say("GOAL!", 1.0f);
            if (score >= 3) { won = 1; c_sfx(SFX_LEVEL); }
            else { f_bx = 0; f_by = 1.8f; f_bz = 0; f_vx = f_vy = f_vz = 0; }
        } else { f_bz = -9.7f; f_vz *= -0.8f; }
    } else if (f_bz > 9.7f) { f_bz = 9.7f; f_vz *= -0.8f; }
}
static void f_draw(void) {
    BeginMode3D(cam(V(f_px * 0.5f, 4.6f, f_pz + 7.4f), V(f_px * 0.3f, 1.4f, -3), 60));
    t3_floor(pack.tex[0], 0, 0, 14, 22, 1.6f, (Color){ 75, 95, 125, 255 });
    for (int s = -1; s <= 1; s += 2) {
        DrawLine3D(V(s * 6.8f, 0.06f, -10), V(s * 6.8f, 0.06f, 10),
                   (Color){ 150, 170, 200, 220 });
        float z = s * 9.8f; Color gc = s < 0 ? P_BUTTER : P_ROSE;
        t3_box(pack.tex[2], -2.2f, 0, z, 0.2f, 2.9f, 0.2f, 1, gc);
        t3_box(pack.tex[2], 2.2f, 0, z, 0.2f, 2.9f, 0.2f, 1, gc);
        t3_box(pack.tex[2], 0, 2.8f, z, 4.6f, 0.2f, 0.2f, 1, gc);
    }
    ball3d(f_bx, f_by, f_bz, 0.42f, P_CREAM);
    guy(f_px, f_py - 0.95f, f_pz, P_SKY, P_PEACH);
    EndMode3D();
}

/* ---- 1: drone derby ---- */
static const float GX[6] = { -2.5f, 2.2f, -1.2f, 2.8f, 0.0f, -1.8f };
static const float GY[6] = { 2.0f, 3.0f, 1.6f, 3.2f, 2.4f, 2.0f };
static const float GZ[6] = { 6, 13, 20, 27, 34, 41 };
static float d_x, d_y, d_z, d_t;
static int d_gate;
static void d_setup(void) { d_x = d_z = d_t = 0; d_y = 2; d_gate = 0; }
static void d_update(Input in, float dt) {
    d_x = t3_clamp(d_x + (float)((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 5.5f * dt, -7, 7);
    d_y = t3_clamp(d_y + (float)((in.up ? 1 : 0) - (in.down ? 1 : 0)) * 4.5f * dt, 0.9f, 5);
    float pz = d_z; d_z += (8.5f + (in.action_down ? 5.5f : 0)) * dt; d_t += dt;
    if (d_gate < 6) {
        float gz = GZ[d_gate];
        if (pz < gz && d_z >= gz) {
            float dx = d_x - GX[d_gate], dy = d_y - GY[d_gate];
            if (dx * dx + dy * dy < 4.41f) { d_gate++; c_sfx(SFX_COIN); say("GATE CLEAR", 0.8f); }
            else { d_z = gz - 4; d_t += 3; c_sfx(SFX_ERROR); say("MISSED +3s", 1.2f); }
        }
    }
    if (d_gate >= 6) { won = 1; score = (int)(5000 - d_t * 40); c_sfx(SFX_LEVEL); }
    else if (d_t > 90) { over = 1; c_sfx(SFX_GAME_OVER); }
}
static void d_draw(void) {
    BeginMode3D(cam(V(d_x, d_y + 2.0f, d_z - 5.0f), V(d_x * 0.8f, d_y + 0.3f, d_z + 7.0f), 70));
    t3_floor(pack.tex[0], 0, 25, 18, 58, 2.0f, (Color){ 52, 58, 86, 255 });
    for (int i = 0; i < 6; i++) {
        Color gc = i == d_gate ? P_BUTTER : i < d_gate ? P_MINT : P_SKY;
        DrawCubeWires(V(GX[i], GY[i], GZ[i]), 4.7f, 3.6f, 0.2f, gc);
    }
    DrawCube(V(d_x, d_y, d_z), 0.9f, 0.3f, 0.9f, P_ROSE);
    DrawCubeWires(V(d_x, d_y, d_z), 0.95f, 0.35f, 0.95f, P_CREAM);
    DrawCube(V(d_x, d_y + 0.14f, d_z), 1.9f, 0.06f, 0.16f, P_CREAM);
    DrawCube(V(d_x, d_y + 0.14f, d_z), 0.16f, 0.06f, 1.6f, P_CREAM);
    EndMode3D();
}

/* ---- 2: splash court ---- */
static float v_px, v_py, v_vy, v_bx, v_by, v_bz, v_bvx, v_bvy, v_bvz;
static int v_ai;
static void v_setup(void) {
    v_px = v_py = v_vy = 0; v_bx = 0; v_by = 2.2f; v_bz = 4.3f;
    v_bvx = 0; v_bvy = 3.4f; v_bvz = -2.6f; v_ai = 0;
}
static void v_update(Input in, float dt) {
    if (in.up_pressed && v_py <= 0.01f) { v_vy = 5.0f; c_sfx(SFX_TICK); }
    v_py += v_vy * dt; v_vy -= 14.0f * dt;
    if (v_py < 0) { v_py = 0; v_vy = 0; }
    v_px = t3_clamp(v_px + (float)((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 4.6f * dt, -4, 4);
    if (in.action && v_bz > 0.4f && v_bz < 6.4f &&
        v_by < 3.2f + v_py && fabsf(v_bx - v_px) < 1.7f) {
        v_bvx = (v_bx - v_px) * 1.3f; v_bvz = -7.0f; v_bvy = 5.4f + v_py;
        c_sfx(SFX_HIT);
    }
    if (v_bz < -1 && v_bz > -5.6f && v_by > 0.3f && v_by < 2.8f &&
        fabsf(v_bx) < 1.3f && v_bvz < 0.5f) {
        v_bvz = 6.8f; v_bvy = 5.0f; v_bvx = v_bx * 0.8f; c_sfx(SFX_TICK);
    }
    float pz = v_bz;
    v_bvy -= 9.8f * dt;
    v_bx += v_bvx * dt; v_by += v_bvy * dt; v_bz += v_bvz * dt;
    if (((pz < 0 && v_bz >= 0) || (pz > 0 && v_bz <= 0)) &&
        v_by < 2.35f && fabsf(v_bx) < 4.7f) {
        v_bz = pz < 0 ? -0.25f : 0.25f; v_bvz *= -0.35f; v_bvy *= 0.6f; c_sfx(SFX_TICK);
    }
    if (v_by < 0.22f) {
        int mine = v_bz < 0;
        if (mine) score++; else v_ai++;
        say(mine ? "POINT!" : "RIVALS SCORE", 1.1f);
        c_sfx(mine ? SFX_SCORE : SFX_HIT);
        if (score >= 5) { won = 1; c_sfx(SFX_LEVEL); }
        else if (v_ai >= 5) { over = 1; c_sfx(SFX_GAME_OVER); }
        else { v_bx = 0; v_by = 2.4f; v_bz = 4.4f; v_bvx = 0; v_bvy = 3.2f; v_bvz = -2.6f; }
    }
}
static void v_draw(void) {
    BeginMode3D(cam(V(v_px * 0.25f, 5.0f, 10.6f), V(0, 1.2f, 0), 62));
    t3_floor(pack.tex[0], 0, 0, 11.4f, 16.5f, 1.3f, (Color){ 236, 220, 196, 255 });
    for (int s = -1; s <= 1; s += 2) {
        DrawLine3D(V(-4.7f, 0.06f, s * 7.2f), V(4.7f, 0.06f, s * 7.2f), P_CREAM);
        DrawLine3D(V(s * 4.7f, 0.06f, -7.2f), V(s * 4.7f, 0.06f, 7.2f), P_CREAM);
        t3_box(pack.tex[1], s * 4.9f, 0, 0, 0.15f, 2.6f, 0.15f, 1, P_PLUM);
    }
    DrawCube(V(0, 2.45f, 0), 9.8f, 0.1f, 0.08f, P_CREAM);
    for (int i = -2; i <= 2; i++)
        DrawLine3D(V(i * 2.1f, 0.1f, 0), V(i * 2.1f, 2.4f, 0), (Color){ 235, 235, 225, 120 });
    DrawLine3D(V(-4.7f, 1.2f, 0), V(4.7f, 1.2f, 0), (Color){ 235, 235, 225, 90 });
    ball3d(v_bx, v_by, v_bz, 0.28f, P_CREAM);
    guy(v_px, v_py, 4.2f, P_MINT, P_PEACH);
    guy(0, 0, -4.2f, P_ROSE, P_PEACH);
    EndMode3D();
}

/* ---- 3: ring toss ---- */
static const float RX[5] = { 0, -2.0f, 2.0f, -3.5f, 3.5f };
static const float RZ[5] = { -3.0f, -5.0f, -5.0f, -8.0f, -8.0f };
static const int RV[5] = { 100, 200, 200, 500, 500 };
static float r_yaw, r_pitch, r_x, r_y, r_z, r_vx, r_vy, r_vz;
static int r_left, r_active;
static bool r_hit[5];
static int r_got(void) { int g = 0; for (int i = 0; i < 5; i++) if (r_hit[i]) g++; return g; }
static void r_setup(void) {
    r_yaw = 0; r_pitch = 0.25f; r_x = 0; r_y = 1.25f; r_z = 6.8f;
    r_vx = r_vy = r_vz = 0; r_left = 10; r_active = 0; memset(r_hit, 0, sizeof r_hit);
}
static void r_update(Input in, float dt) {
    r_yaw = t3_clamp(r_yaw + (float)((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 1.1f * dt,
                     -0.6f, 0.6f);
    r_pitch = t3_clamp(r_pitch + (float)((in.up ? 1 : 0) - (in.down ? 1 : 0)) * 0.9f * dt,
                       0, 0.85f);
    if (in.action && !r_active && r_left > 0) {
        r_left--; r_active = 1; r_x = 0; r_y = 1.25f; r_z = 6.8f;
        r_vx = sinf(r_yaw) * 9; r_vz = -cosf(r_yaw) * 9;
        r_vy = 3.0f + r_pitch * 8.0f; c_sfx(SFX_TICK);
    }
    if (r_active) {
        r_vy -= 9.8f * dt; r_x += r_vx * dt; r_y += r_vy * dt; r_z += r_vz * dt;
        if (r_y <= 0.05f) {
            r_y = 0.05f; r_active = 0;
            int best = -1; float bd = 0.81f;
            for (int i = 0; i < 5; i++) if (!r_hit[i]) {
                float d = t3_dist2(r_x, r_z, RX[i], RZ[i]);
                if (d < bd) { bd = d; best = i; }
            }
            if (best >= 0) { r_hit[best] = true; score += RV[best]; c_sfx(SFX_COIN); say("RINGER!", 1.1f); }
            else { c_sfx(SFX_ERROR); say("MISS", 0.8f); }
        }
    }
    if (!won && ((r_left <= 0 && !r_active) || r_got() == 5)) {
        if (r_got() == 5) score += 250;
        won = 1; c_sfx(SFX_LEVEL);
    }
}
static void r_draw(void) {
    Vector3 p = V(0, 1.65f, 7.8f);
    float cp = cosf(r_pitch);
    Vector3 d = V(sinf(r_yaw) * cp, sinf(r_pitch), -cosf(r_yaw) * cp);
    BeginMode3D(cam(p, V(p.x + d.x * 7, p.y + d.y * 7, p.z + d.z * 7), 62));
    t3_floor(pack.tex[0], 0, -2, 18, 20, 1.7f, (Color){ 88, 110, 86, 255 });
    for (int i = 0; i < 5; i++) {
        DrawCylinder(V(RX[i], 0, RZ[i]), 0.18f, 0.14f, 1.0f, 8, P_BUTTER);
        DrawSphere(V(RX[i], 1.02f, RZ[i]), 0.22f, P_CREAM);
        if (r_hit[i]) ring3d(RX[i], 0.8f, RZ[i], 0.38f, P_MINT);
    }
    if (r_active) { ring3d(r_x, r_y, r_z, 0.34f, P_ROSE); ring3d(r_x, r_y + 0.04f, r_z, 0.34f, P_BUTTER); }
    EndMode3D();
    c_rect(SCREEN_W * 0.5f - 2, SCREEN_H * 0.5f - 1, 4, 2, P_CREAM);
}

/* ---- 4: bowling 3d ---- */
static const float PX[10] = { 0, -0.45f, 0.45f, -0.9f, 0, 0.9f, -1.35f, -0.45f, 0.45f, 1.35f };
static const float PZ[10] = { -8.8f, -8.2f, -8.2f, -7.6f, -7.6f, -7.6f, -7.0f, -7.0f, -7.0f, -7.0f };
static bool b_pin[10];
static float b_x, b_z, b_vx, b_vz, b_aim, b_spin, b_pow, b_res;
static int b_phase, b_frame, b_left;
static void b_reset_pins(void) { for (int i = 0; i < 10; i++) b_pin[i] = true; b_left = 10; }
static void b_setup(void) {
    b_x = 0; b_z = 8; b_vx = b_vz = b_aim = b_spin = 0; b_pow = 0.3f;
    b_res = 0; b_phase = b_frame = 0; b_reset_pins();
}
static void b_update(Input in, float dt) {
    if (b_phase == 0) {
        b_aim = t3_clamp(b_aim + (float)((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 0.9f * dt, -1, 1);
        b_spin = t3_clamp(b_spin + (float)((in.up ? 1 : 0) - (in.down ? 1 : 0)) * 0.9f * dt, -1, 1);
        if (in.action) { b_phase = 1; b_pow = 0.3f; }
    } else if (b_phase == 1) {
        b_pow += dt * 0.85f;
        if (b_pow > 1) b_pow = 0.3f;
        if (!in.action_down) {
            b_phase = 2; b_x = b_aim; b_z = 7.5f;
            b_vx = b_spin * 1.2f; b_vz = -(7.0f + b_pow * 8.0f); c_sfx(SFX_HIT);
        }
    } else if (b_phase == 2) {
        b_vx += b_spin * 1.7f * dt; b_x += b_vx * dt; b_z += b_vz * dt;
        for (int i = 0; i < 10; i++) if (b_pin[i]) {
            float dx = b_x - PX[i], dz = b_z - PZ[i];
            if (dx * dx + dz * dz < 0.3025f) {
                b_pin[i] = false; b_left--; c_sfx(SFX_TICK);
                for (int j = 0; j < 10; j++) if (b_pin[j] &&
                    t3_dist2(PX[i], PZ[i], PX[j], PZ[j]) < 0.52f) { b_pin[j] = false; b_left--; }
            }
        }
        if (b_z < -10.2f || b_z > 9.5f || b_x < -4 || b_x > 4) { b_phase = 3; b_res = 1.0f; }
    } else {
        b_res -= dt;
        if (b_res <= 0) {
            int down = 10 - b_left;
            score += down * 10;
            if (b_left == 0) score += 50;
            b_frame++;
            if (b_frame >= 5) { won = 1; c_sfx(SFX_LEVEL); }
            else { b_phase = 0; b_reset_pins(); b_x = 0; b_z = 8; b_vx = b_vz = 0; b_pow = 0.3f; }
        }
    }
}
static void b_draw(void) {
    BeginMode3D(cam(V(b_x * 0.1f, 2.55f, 10.8f), V(b_x * 0.2f, 0.7f, -5), 58));
    t3_floor(pack.tex[3], 0, -1, 3.8f, 18, 1.0f, (Color){ 210, 190, 160, 255 });
    for (int s = -1; s <= 1; s += 2)
        t3_box(pack.tex[1], s * 2.15f, -0.1f, -1, 0.3f, 0.3f, 18, 1, P_PLUM2);
    DrawLine3D(V(-1.8f, 0.06f, 7.2f), V(1.8f, 0.06f, 7.2f), P_ROSE);
    for (int i = 0; i < 10; i++) {
        if (b_pin[i]) DrawCapsule(V(PX[i], 0.08f, PZ[i]), V(PX[i], 0.9f, PZ[i]), 0.16f, 3, 5, P_CREAM);
        else DrawCube(V(PX[i], 0.14f, PZ[i]), 0.28f, 0.28f, 0.8f, P_CREAM);
    }
    if (b_phase >= 2) ball3d(b_x, 0.32f, b_z, 0.36f, P_SKY);
    else DrawSphere(V(b_aim, 0.32f, 7.4f), 0.36f, P_SKY);
    EndMode3D();
}

/* ---- shell ---- */
static const char *end_stat(void) { return TextFormat("FINAL SCORE %d", score); }
static const char *statline(void) {
    switch (mode) {
    case 0: return TextFormat("GOALS %d/3", score);
    case 1: return TextFormat("GATE %d/6  %.1fs", d_gate, d_t);
    case 2: return TextFormat("YOU %d  RIVAL %d", score, v_ai);
    case 3: return TextFormat("PEGS %d/5  THROWS %d", r_got(), r_left);
    default: return TextFormat("FRAME %d/5  PINS %d", b_frame < 5 ? b_frame + 1 : 5, 10 - b_left);
    }
}
static void ui(void) {
    Color a = mode == 0 ? P_BUTTER : mode == 1 ? P_SKY : mode == 2 ? P_PEACH :
              mode == 3 ? P_MINT : P_ROSE;
    c_rect(0, 0, SCREEN_W, 30, (Color){ 12, 12, 22, 236 });
    c_rect(0, 30, SCREEN_W, 2, a);
    c_text_scale(TextFormat("%s  %s", NM[mode], statline()), 6, 8, 1, P_CREAM);
    if (mode == 4 && b_phase == 1)
        c_bar(404, 8, 64, 7, b_pow, P_BUTTER, (Color){ 40, 36, 50, 255 });
    c_text_scale(CT[mode], 6, 258, 1, (Color){ 205, 195, 215, 255 });
    if (msg_t > 0) {
        c_rect(120, 40, 240, 20, (Color){ 16, 14, 24, 225 });
        c_text_center(msg, 240, 45, 8, P_CREAM);
    }
    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 10, 10, 20, 242 });
        c_text_center(NM[mode], 240, 64, 24, P_CREAM);
        c_text_center(EN[mode], 240, 108, 8, P_LAVENDER);
        c_text_center(CT[mode], 240, 148, 8, P_MINT);
        c_text_center("ENTER BEGIN", 240, 186, 8, P_BUTTER);
    } else if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 10, 8, 16, 224 });
        c_text_center(!won ? "GAME OVER" : (mode == 0 || mode == 2) ? "YOU WIN" : "EVENT COMPLETE",
                      240, 66, 20, won ? P_SAGE : P_ROSE);
        c_text_center(end_stat(), 240, 118, 8, P_CREAM);
        c_text_center("R TO PLAY AGAIN", 240, 168, 8, P_BUTTER);
    }
}

void sport3d_kit_init(int m) {
    if (m < 0 || m > 4) m = 0;
    mode = m; over = won = 0; score = 0;
    intro_t = 3; msg_t = 0; anim = 0; msg[0] = 0;
    switch (mode) {
    case 0: f_setup(); break;
    case 1: d_setup(); break;
    case 2: v_setup(); break;
    case 3: r_setup(); break;
    default: b_setup(); break;
    }
}
void sport3d_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) sport3d_kit_init(mode);
        return;
    }
    if (in.restart) { sport3d_kit_init(mode); return; }
    if (intro_t > 0) { intro_t -= dt; if (in.action || in.confirm) intro_t = 0; return; }
    anim += dt;
    if (msg_t > 0) msg_t -= dt;
    switch (mode) {
    case 0: f_update(in, dt); break;
    case 1: d_update(in, dt); break;
    case 2: v_update(in, dt); break;
    case 3: r_update(in, dt); break;
    default: b_update(in, dt); break;
    }
}
void sport3d_kit_draw(void) {
    Color top = mode == 0 ? (Color){ 14, 18, 36, 255 } : mode == 1 ? (Color){ 18, 20, 44, 255 } :
                mode == 2 ? (Color){ 48, 34, 44, 255 } : mode == 3 ? (Color){ 26, 34, 26, 255 } :
                (Color){ 30, 24, 34, 255 };
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, top, (Color){ 8, 8, 14, 255 });
    t3_pack_load(&pack, mode < 2 ? 4 : 2);
    switch (mode) {
    case 0: f_draw(); break;
    case 1: d_draw(); break;
    case 2: v_draw(); break;
    case 3: r_draw(); break;
    default: b_draw(); break;
    }
    ui();
}
const char *sport3d_kit_hud(void) { return TextFormat("%s   SCORE %d", NM[mode], score); }
