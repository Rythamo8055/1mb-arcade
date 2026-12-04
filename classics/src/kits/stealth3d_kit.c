#include "stealth3d_kit.h"
#include "threed.h"
#include <math.h>
#include <string.h>

typedef struct { float x, z, w, d, h; } Blk;
typedef struct {
    const char *name, *who, *line, *thing, *meter;
    const Blk *b; int nb, need;
    float it[3][2], ex, ez, hd[3][2], rt[4][2];
    Color fl, wall, prop, glow;
} MDef;

static const Blk B0[] = {
    { -2.6f, -2.0f, 0.4f, 5.0f, 3.0f }, { 2.6f, 3.0f, 0.4f, 5.0f, 3.0f },
    { 0.0f, -3.6f, 4.6f, 0.4f, 3.0f }, { 6.0f, 0.2f, 4.0f, 0.4f, 3.0f },
    { -6.6f, 5.6f, 1.4f, 1.4f, 1.15f }, { 5.6f, -5.6f, 1.6f, 1.6f, 1.15f },
    { -7.4f, -0.8f, 1.2f, 1.2f, 1.15f }, { 3.4f, 4.8f, 1.3f, 1.3f, 1.15f },
};
static const Blk B1[] = {
    { -4.0f, 0.0f, 0.4f, 7.0f, 3.0f }, { 4.0f, 2.0f, 0.4f, 7.0f, 3.0f },
    { -1.0f, -2.0f, 6.0f, 0.4f, 3.0f }, { 2.0f, 3.0f, 4.0f, 0.4f, 3.0f },
    { -7.2f, 6.6f, 1.4f, 1.4f, 1.15f }, { 7.4f, -5.6f, 1.6f, 1.6f, 1.15f },
    { -6.0f, -6.8f, 1.2f, 1.2f, 1.15f }, { 1.2f, -6.4f, 1.3f, 1.3f, 1.15f },
    { 6.8f, 0.8f, 1.2f, 1.2f, 1.15f },
};
static const Blk B2[] = {
    { -4.0f, -4.0f, 1.0f, 1.0f, 3.0f }, { 4.0f, -4.0f, 1.0f, 1.0f, 3.0f },
    { -4.0f, 4.0f, 1.0f, 1.0f, 3.0f }, { 4.0f, 4.0f, 1.0f, 1.0f, 3.0f },
    { -7.0f, 0.0f, 1.0f, 1.0f, 3.0f }, { 7.0f, 0.0f, 1.0f, 1.0f, 3.0f },
    { 0.0f, 2.0f, 1.4f, 1.4f, 1.15f }, { -2.0f, -6.0f, 1.3f, 1.3f, 1.15f },
    { 5.0f, -1.8f, 1.2f, 1.2f, 1.15f },
};
static const Blk B3[] = {
    { -2.4f, -2.5f, 0.4f, 9.0f, 3.0f }, { 3.2f, 2.0f, 0.4f, 8.0f, 3.0f },
    { 0.0f, -1.0f, 3.6f, 0.4f, 3.0f }, { 6.4f, 6.4f, 5.2f, 0.4f, 3.0f },
    { -7.4f, 4.8f, 1.6f, 1.2f, 1.2f }, { 6.8f, -5.2f, 1.8f, 1.4f, 1.2f },
    { -5.2f, -7.4f, 1.4f, 1.2f, 1.2f }, { 1.2f, 3.4f, 1.4f, 1.4f, 1.2f },
};
static const Blk B4[] = {
    { 0.0f, 4.2f, 8.0f, 1.0f, 2.2f }, { 0.0f, -4.2f, 8.0f, 1.0f, 2.2f },
    { -5.5f, 0.0f, 1.0f, 7.0f, 2.2f }, { 5.5f, 0.0f, 1.0f, 7.0f, 2.2f },
    { -8.2f, 7.4f, 1.4f, 1.4f, 1.2f }, { 8.2f, 7.4f, 1.4f, 1.4f, 1.2f },
    { -8.2f, -1.8f, 1.2f, 1.2f, 1.2f },
};

static const MDef MD[5] = {
    { "NIGHT SHIFT 3D", "MARLOW // GUARD", "Steal 3 files. Reach the exit. Marlow is awake.",
      "FILE", "SEEN",
      B0, 8, 3, { { -6.5f, -5.5f }, { 6.5f, 4.6f }, { 0.0f, 6.8f } }, 0.0f, -8.6f,
      { { -5.1f, 5.6f }, { 4.2f, -5.6f }, { 4.8f, 4.8f } },
      { { 7.6f, 7.6f }, { -7.6f, 7.6f }, { -7.6f, -7.6f }, { 7.6f, -7.6f } },
      { 150, 162, 180, 255 }, { 190, 202, 220, 255 }, { 150, 132, 108, 255 }, { 255, 232, 160, 255 } },
    { "HOLLOW FLOOR", "THE LANK // WALKER", "Find 3 keys. Take the stair. It hears footsteps.",
      "KEY", "STALK",
      B1, 9, 3, { { 7.6f, 7.4f }, { -7.6f, -7.4f }, { 0.0f, -7.5f } }, 8.0f, -8.0f,
      { { -6.0f, 6.6f }, { 6.1f, -5.6f }, { 0.0f, -6.4f } },
      { { 0.0f, -5.0f }, { 7.0f, -1.5f }, { -7.0f, 4.0f }, { -4.0f, -7.0f } },
      { 150, 132, 116, 255 }, { 172, 155, 138, 255 }, { 128, 108, 88, 255 }, { 220, 186, 120, 255 } },
    { "SIGNAL LOST", "THE STATIC // THREE", "Reach the antenna. Sound draws them.",
      "SIGNAL", "NOISE",
      B2, 9, 1, { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f } }, 0.0f, -8.4f,
      { { -4.0f, -2.5f }, { 4.0f, -2.5f }, { 0.0f, 0.0f } },
      { { -6.0f, -4.0f }, { 6.0f, 2.0f }, { 2.0f, 5.0f }, { 0.0f, 0.0f } },
      { 120, 150, 152, 255 }, { 160, 190, 190, 255 }, { 110, 130, 126, 255 }, { 130, 230, 220, 255 } },
    { "THE TENANT", "MR VOSS // TENANT", "Steal 3 objects. Mr Voss is always home.",
      "OBJECT", "NOTICE",
      B3, 8, 3, { { -7.6f, 0.6f }, { 7.6f, -7.6f }, { 0.0f, 5.6f } }, -8.2f, -8.0f,
      { { -6.0f, 4.8f }, { 5.4f, -5.2f }, { -3.8f, -7.4f } },
      { { -6.0f, 5.2f }, { 6.0f, 5.2f }, { 6.0f, -4.0f }, { -6.0f, -4.0f } },
      { 170, 144, 138, 255 }, { 208, 178, 170, 255 }, { 140, 112, 100, 255 }, { 255, 200, 140, 255 } },
    { "COLD ROOM", "THE FROST // SHAPE", "Light 3 heaters. The cold is not empty.",
      "HEATER", "DREAD",
      B4, 7, 3, { { -8.0f, -7.0f }, { 8.0f, -7.0f }, { 0.0f, 0.0f } }, 0.0f, 0.0f,
      { { -7.0f, 7.4f }, { 7.0f, 7.4f }, { 2.2f, 0.0f } },
      { { 0.0f, -8.0f }, { 7.8f, -7.0f }, { 0.0f, 8.0f }, { -7.8f, 3.0f } },
      { 130, 158, 174, 255 }, { 176, 202, 216, 255 }, { 120, 140, 150, 255 }, { 160, 224, 255, 255 } },
};

typedef struct { float sense, fov, base, chase, gain; } Ai;
static const Ai AI[5] = {
    { 7.0f, 0.62f, 1.0f, 1.55f, 55 },
    { 6.0f, 0.80f, 0.75f, 2.0f, 42 },
    { 0, 0, 0, 0, 0 },
    { 5.5f, 0.68f, 0.8f, 0.9f, 52 },
    { 0, 0, 0, 0, 0 },
};

#define CFG (MD[mode])
#define BOUND 9.3f
#define PR 0.34f

static int mode, out, got, igot[3], sneak, nfoe, wp;
static float px, pz, yaw, alert, temp, anim, intro_t, noise_t, noise_x, noise_z;
static float cd, step_t, dwell;
static float en_x[3], en_z[3], en_yaw[3];
static float item_x[3], item_z[3], exit_x, exit_z, hide_x[3], hide_z[3];

static bool solid(float x, float z, float r) {
    if (x < -BOUND + r || x > BOUND - r || z < -BOUND + r || z > BOUND - r) return true;
    for (int i = 0; i < CFG.nb; i++) {
        const Blk *b = &CFG.b[i];
        if (x > b->x - b->w * 0.5f - r && x < b->x + b->w * 0.5f + r &&
            z > b->z - b->d * 0.5f - r && z < b->z + b->d * 0.5f + r) return true;
    }
    return false;
}

static bool seg_hit(float ax, float az, float bx, float bz, const Blk *b) {
    float hx = b->w * 0.5f, hz = b->d * 0.5f;
    float dx = bx - ax, dz = bz - az, t0 = 0, t1 = 1;
    if (fabsf(dx) < 1e-5f) {
        if (ax < b->x - hx || ax > b->x + hx) return false;
    } else {
        float a = (b->x - hx - ax) / dx, c = (b->x + hx - ax) / dx;
        if (a > c) { float t = a; a = c; c = t; }
        if (a > t0) t0 = a;
        if (c < t1) t1 = c;
        if (t0 > t1) return false;
    }
    if (fabsf(dz) < 1e-5f) {
        if (az < b->z - hz || az > b->z + hz) return false;
    } else {
        float a = (b->z - hz - az) / dz, c = (b->z + hz - az) / dz;
        if (a > c) { float t = a; a = c; c = t; }
        if (a > t0) t0 = a;
        if (c < t1) t1 = c;
        if (t0 > t1) return false;
    }
    return true;
}

static bool clear_sight(float ax, float az, float bx, float bz) {
    for (int i = 0; i < CFG.nb; i++) {
        const Blk *b = &CFG.b[i];
        if (b->h < 1.8f && !sneak) continue;
        if (seg_hit(ax, az, bx, bz, b)) return false;
    }
    return true;
}

static bool hidden(void) {
    if (!sneak) return false;
    for (int i = 0; i < 3; i++) if (t3_dist2(px, pz, hide_x[i], hide_z[i]) < 1.44f) return true;
    return false;
}

static bool sees(float range, float fov) {
    if (hidden()) return false;
    for (int i = 0; i < nfoe; i++) {
        float dx = px - en_x[i], dz = pz - en_z[i], d2 = dx * dx + dz * dz;
        if (d2 > range * range) continue;
        if (fov > 0 && fabsf(t3_angle_diff(atan2f(dz, dx), en_yaw[i])) > fov) continue;
        if (clear_sight(en_x[i], en_z[i], px, pz)) return true;
    }
    return false;
}

static void fear(float amt, float dt) { alert += amt * dt; if (alert > 100) alert = 100; }

static void foe_move(int i, float tx, float tz, float spd, float dt) {
    float dx = tx - en_x[i], dz = tz - en_z[i], d = sqrtf(dx * dx + dz * dz);
    if (d < 0.2f) return;
    float s = spd * dt;
    if (s > d) s = d;
    dx = dx / d * s; dz = dz / d * s;
    if (!solid(en_x[i] + dx, en_z[i], 0.2f)) en_x[i] += dx;
    if (!solid(en_x[i], en_z[i] + dz, 0.2f)) en_z[i] += dz;
    en_yaw[i] = atan2f(tz - en_z[i], tx - en_x[i]);
}

static void lose(void) { if (!out) { out = 2; c_sfx(SFX_GAME_OVER); c_shake(4); } }
static void win(void) { if (!out) { out = 1; if (mode == 2) got = 1; c_sfx(SFX_LEVEL); } }

static void interact(void) {
    int i;
    if (mode == 2) {
        if (t3_dist2(px, pz, exit_x, exit_z) < 5.29f) win();
        return;
    }
    if (mode == 4) {
        for (i = 0; i < 3; i++) if (!igot[i] && t3_dist2(px, pz, item_x[i], item_z[i]) < 2.25f) {
            igot[i] = 1; got++; temp += 18; if (temp > 100) temp = 100;
            c_sfx(SFX_CONFIRM); if (got == 3) win();
            return;
        }
        return;
    }
    for (i = 0; i < 3; i++) if (!igot[i] && t3_dist2(px, pz, item_x[i], item_z[i]) < 1.82f) {
        igot[i] = 1; got++; c_sfx(SFX_COIN);
        return;
    }
    if (t3_dist2(px, pz, exit_x, exit_z) < 2.89f) {
        if (got == 3) win();
        else c_sfx(SFX_ERROR);
    }
}

void stealth3d_kit_init(int m) {
    if (m < 0 || m > 4) m = 0;
    mode = m; out = 0; got = 0; alert = 0; temp = m == 4 ? 78.0f : 0.0f;
    intro_t = 3.8f; anim = 0; noise_t = 0; cd = 0; dwell = 0;
    step_t = 0; sneak = 0; wp = 1;
    memset(igot, 0, sizeof igot);
    for (int i = 0; i < 3; i++) {
        item_x[i] = CFG.it[i][0]; item_z[i] = CFG.it[i][1];
        hide_x[i] = CFG.hd[i][0]; hide_z[i] = CFG.hd[i][1];
    }
    exit_x = CFG.ex; exit_z = CFG.ez;
    px = mode == 1 ? -8.0f : 0.0f;
    pz = mode == 2 ? 8.6f : mode == 4 ? 8.4f : 8.2f;
    yaw = -T3_PI * 0.5f;
    nfoe = mode == 2 ? 3 : 1;
    for (int i = 0; i < nfoe; i++) {
        en_x[i] = CFG.rt[i][0]; en_z[i] = CFG.rt[i][1];
        int n = (i + 1) & 3;
        en_yaw[i] = atan2f(CFG.rt[n][1] - CFG.rt[i][1], CFG.rt[n][0] - CFG.rt[i][0]);
    }
}

static void foes(float dt) {
    if (mode == 2) {
        float best = 9999;
        for (int i = 0; i < 3; i++) {
            if (noise_t > 0) foe_move(i, noise_x, noise_z, 0.9f + i * 0.18f, dt);
            float d2 = t3_dist2(px, pz, en_x[i], en_z[i]);
            if (d2 < best) best = d2;
        }
        float d = sqrtf(best);
        if (d < 4.2f) fear((4.2f - d) * 26.0f, dt);
        else { alert -= 22 * dt; if (alert < 0) alert = 0; }
        if (d < 0.85f) lose();
        return;
    }
    if (mode == 4) {
        float tx = noise_t > 0 ? noise_x : px, tz = noise_t > 0 ? noise_z : pz;
        foe_move(0, tx, tz, temp < 50.0f ? 1.4f : 0.55f, dt);
        float d2 = t3_dist2(px, pz, en_x[0], en_z[0]);
        if (d2 < 1.21f) { temp -= 16 * dt; fear(35, dt); c_shake(2); }
        else if (d2 < 16.0f) fear((4.0f - sqrtf(d2)) * 6.0f, dt);
        else { alert -= 18 * dt; if (alert < 0) alert = 0; }
        return;
    }
    float tx, tz;
    if (noise_t > 0) { tx = noise_x; tz = noise_z; }
    else { tx = CFG.rt[wp][0]; tz = CFG.rt[wp][1]; }
    if (dwell > 0) {
        dwell -= dt;
        en_yaw[0] += sinf(anim * 1.5f) * 1.2f * dt;
    } else {
        foe_move(0, tx, tz, noise_t > 0 ? AI[mode].chase * 0.9f : AI[mode].base, dt);
        if (noise_t <= 0 && t3_dist2(en_x[0], en_z[0], tx, tz) < 0.35f) {
            wp = (wp + 1) & 3;
            if (mode == 3) dwell = 2.0f;
        }
    }
    if (sees(AI[mode].sense * (sneak ? 0.65f : 1.0f), AI[mode].fov)) fear(AI[mode].gain, dt);
    else { alert -= 15 * dt; if (alert < 0) alert = 0; }
}

void stealth3d_kit_update(Input in, float dt) {
    if (dt > 0.1f) dt = 0.1f;
    if (in.restart) { stealth3d_kit_init(mode); return; }
    if (out) { if (in.confirm || in.action) stealth3d_kit_init(mode); return; }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.confirm || in.action) intro_t = 0;
        return;
    }
    if (cd > 0) cd -= dt;
    if (noise_t > 0) noise_t -= dt;
    anim += dt;
    if (in.hold) sneak = !sneak;
    yaw += ((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 2.0f * dt;
    float fwd = (float)((in.up ? 1 : 0) - (in.down ? 1 : 0));
    float spd = sneak ? 1.3f : 2.9f;
    if (fwd != 0) {
        float dx = cosf(yaw) * fwd * spd * dt, dz = sinf(yaw) * fwd * spd * dt;
        if (!solid(px + dx, pz, PR)) px += dx;
        if (!solid(px, pz + dz, PR)) pz += dz;
    }
    if (in.confirm) { interact(); if (out) return; }
    if (in.action && cd <= 0) {
        noise_x = px + cosf(yaw) * 3.4f;
        noise_z = pz + sinf(yaw) * 3.4f;
        noise_t = 3.6f; cd = 2.0f; c_sfx(SFX_TICK);
    }
    if (fwd != 0 && !sneak && noise_t < 0.45f && mode != 0 && mode != 3) {
        step_t -= dt;
        if (step_t <= 0) {
            noise_x = px; noise_z = pz; noise_t = mode == 2 ? 0.8f : 0.5f;
            step_t = mode == 4 ? 1.1f : 0.65f;
        }
    } else if (fwd == 0) step_t = 0;
    foes(dt);
    if (mode == 4) {
        temp -= (1.15f - got * 0.18f) * dt;
        if (temp <= 0) { temp = 0; lose(); }
    }
    if (alert >= 100) lose();
}

static Texture2D *pack_tex(void) {
    static T3Pack p[2];
    int k = (mode == 2 || mode == 3) ? 0 : 1;
    t3_pack_load(&p[k], k ? 3 : 0);
    return p[k].tex;
}

static void cone(float x, float z, float a, float range, Color c) {
    Vector3 o = { x, 0.06f, z };
    Vector3 b = { x + cosf(a - 0.55f) * range, 0.06f, z + sinf(a - 0.55f) * range };
    Vector3 d = { x + cosf(a + 0.55f) * range, 0.06f, z + sinf(a + 0.55f) * range };
    DrawTriangle3D(o, b, d, c);
    DrawTriangle3D(o, d, b, c);
}

static void draw_foes(void) {
    if (mode == 0 || mode == 3)
        cone(en_x[0], en_z[0], en_yaw[0], mode == 0 ? 6.2f : 4.4f,
             mode == 0 ? (Color){ 255, 238, 170, 26 } : (Color){ 255, 200, 130, 22 });
    for (int i = 0; i < nfoe; i++) {
        float x = en_x[i], z = en_z[i];
        if (mode == 4) {
            Color fc = { 170, 215, 255, (unsigned char)(150 + 60 * (1.0f - temp / 100.0f)) };
            DrawSphere((Vector3){ x, 0.9f, z }, 0.46f, fc);
            DrawSphere((Vector3){ x, 1.7f, z }, 0.3f, fc);
            DrawSphereWires((Vector3){ x, 1.25f, z }, 0.72f, 6, 8,
                            (Color){ 210, 245, 255, 80 });
        } else {
            float h = mode == 1 ? 2.1f : mode == 3 ? 1.5f : 1.65f;
            DrawCylinder((Vector3){ x, 0, z }, 0.18f, mode == 1 ? 0.34f : 0.4f, h, 6,
                         (Color){ 34, 30, 36, 255 });
            DrawSphere((Vector3){ x, h + 0.18f, z }, 0.25f, (Color){ 62, 52, 58, 255 });
            DrawSphere((Vector3){ x + 0.08f, h + 0.2f, z }, 0.035f, CFG.glow);
            DrawSphere((Vector3){ x - 0.08f, h + 0.2f, z }, 0.035f, CFG.glow);
            if (mode == 1) {
                DrawLine3D((Vector3){ x - 0.28f, h - 0.3f, z }, (Vector3){ x - 0.5f, 0.35f, z },
                           (Color){ 34, 30, 36, 255 });
                DrawLine3D((Vector3){ x + 0.28f, h - 0.3f, z }, (Vector3){ x + 0.5f, 0.35f, z },
                           (Color){ 34, 30, 36, 255 });
            } else if (mode == 2)
                DrawCubeWires((Vector3){ x, h * 0.5f, z }, 0.55f, h, 0.45f,
                              (Color){ 100, 190, 190, 75 });
        }
    }
}

void stealth3d_kit_draw(void) {
    Texture2D *t = pack_tex();
    ClearBackground((Color){ 8, 10, 15, 255 });
    Camera3D cam = { 0 };
    float eye = sneak ? 1.12f : 1.62f;
    eye += sinf(anim * 7.0f) * 0.02f;
    cam.position = (Vector3){ px, eye, pz };
    cam.target = (Vector3){ px + cosf(yaw) * 6, eye - 0.06f, pz + sinf(yaw) * 6 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 72;
    cam.projection = CAMERA_PERSPECTIVE;

    BeginMode3D(cam);
    t3_floor(t[0], 0, 0, 20, 20, 1.8f, CFG.fl);
    if (mode != 2) {
        DrawCube((Vector3){ 0, 3.28f, 0 }, 20, 0.16f, 20, (Color){ 12, 14, 19, 255 });
        Color wt = CFG.wall;
        wt.r /= 2; wt.g /= 2; wt.b /= 2;
        t3_box(t[1], 0, 0, -9.7f, 20, 3.2f, 0.6f, 2, wt);
        t3_box(t[1], 0, 0, 9.7f, 20, 3.2f, 0.6f, 2, wt);
        t3_box(t[1], -9.7f, 0, 0, 0.6f, 3.2f, 20, 2, wt);
        t3_box(t[1], 9.7f, 0, 0, 0.6f, 3.2f, 20, 2, wt);
    }
    for (int i = 0; i < CFG.nb; i++) {
        const Blk *b = &CFG.b[i];
        t3_box(t[b->h < 1.8f ? 2 : 1], b->x, 0, b->z, b->w, b->h, b->d, 1.4f,
               b->h < 1.8f ? CFG.prop : CFG.wall);
    }
    if (mode == 2) {
        t3_box(t[3], exit_x, 0, exit_z, 0.34f, 3.0f, 0.34f, 1, CFG.prop);
    } else if (mode != 4) {
        t3_box(t[3], exit_x, 0, exit_z, 1.4f, 2.1f, 0.25f, 1,
               got == 3 ? CFG.glow : (Color){ 62, 60, 66, 255 });
    }
    for (int i = 0; i < 3; i++) {
        if (mode == 4) {
            t3_box(t[2], item_x[i], 0, item_z[i], 0.6f, 1.45f, 0.6f, 1,
                   igot[i] ? (Color){ 110, 86, 64, 255 } : (Color){ 78, 86, 94, 255 });
            DrawSphere((Vector3){ item_x[i], 1.6f, item_z[i] }, 0.18f,
                       igot[i] ? (Color){ 255, 160, 80, 255 } : CFG.glow);
        } else if (!igot[i]) {
            DrawCube((Vector3){ item_x[i], 0.95f + sinf(anim * 2.4f + i) * 0.1f, item_z[i] },
                     0.26f, 0.26f, 0.26f, CFG.glow);
        }
    }
    if (sneak) for (int i = 0; i < 3; i++)
        t3_box(t[0], hide_x[i], 0.035f, hide_z[i], 1.3f, 0.02f, 1.3f, 1,
               hidden() ? (Color){ 130, 220, 160, 60 } : (Color){ 90, 120, 110, 28 });
    draw_foes();
    EndMode3D();

    Color dark = { 8, 10, 15, 235 };
    c_rect(0, 0, SCREEN_W, 38, dark);
    c_text_scale(CFG.name, 6, 7, 1, CFG.glow);
    c_text_scale(TextFormat("%s %d/%d  %s %d", CFG.thing, got, CFG.need, CFG.meter, (int)alert),
                 250, 7, 1, (Color){ 235, 232, 220, 255 });
    if (mode == 4)
        c_text_scale(TextFormat("TEMP %d", (int)temp), 6, 20, 1,
                     temp < 25 ? P_ROSE : (Color){ 172, 172, 182, 255 });
    c_rect(330, 24, 130, 5, (Color){ 30, 32, 40, 255 });
    c_rect(330, 24, 130 * alert / 100.0f, 5, alert > 70 ? P_ROSE : CFG.glow);
    c_rect(0, SCREEN_H - 22, SCREEN_W, 22, dark);
    c_text_scale("ARROWS MOVE  ENTER USE  SPACE LURE  C SNEAK", 6, SCREEN_H - 15,
                 1, (Color){ 160, 162, 172, 255 });
    int near = -1;
    if (mode == 2 && t3_dist2(px, pz, exit_x, exit_z) < 5.3f) near = 9;
    else if (mode == 4) {
        for (int i = 0; i < 3; i++)
            if (!igot[i] && t3_dist2(px, pz, item_x[i], item_z[i]) < 2.25f) near = i;
    } else {
        for (int i = 0; i < 3; i++)
            if (!igot[i] && t3_dist2(px, pz, item_x[i], item_z[i]) < 1.9f) near = i;
        if (near < 0 && t3_dist2(px, pz, exit_x, exit_z) < 3.0f) near = got == 3 ? 8 : 7;
    }
    if (near >= 0)
        c_text_center(near == 9 ? "ENTER ANTENNA" : near == 8 ? "ENTER LEAVE" :
                      near == 7 ? "EXIT LOCKED" : mode == 4 ? "ENTER HEATER" :
                      TextFormat("ENTER TAKE %s", CFG.thing),
                      240, SCREEN_H - 42, 8, CFG.glow);

    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 4, 6, 10, 240 });
        c_rect(46, 42, 388, 186, (Color){ 9, 13, 19, 248 });
        c_text_center(CFG.name, 240, 62, 24, CFG.glow);
        c_text_center(CFG.who, 240, 98, 10, (Color){ 235, 232, 220, 255 });
        c_text_center(CFG.line, 240, 132, 8, (Color){ 178, 178, 188, 255 });
        c_text_center("ENTER TO BEGIN", 240, 192, 8, (Color){ 240, 236, 222, 255 });
    }
    if (out) {
        static const char *TT[2][5] = {
            { "CLOCKED OUT", "ABOVE THE FLOOR", "CARRIER WAVE", "MOVING OUT", "WARM AGAIN" },
            { "CAUGHT ON SHIFT", "TAKEN BELOW", "SIGNAL EATEN", "STILL HOME", "FROZEN THROUGH" } };
        int k = out - 1;
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 4, 6, 10, 236 });
        c_rect(70, 48, 340, 174, P_CREAM);
        c_text_center(TT[k][mode], 240, 72, 20, out == 1 ? P_SAGE : P_ROSE);
        c_text_center(TextFormat("%s %d/%d   %s %d%%", CFG.thing, got, CFG.need,
                                 CFG.meter, (int)alert), 240, 112, 8, P_PLUM);
        c_text_center("R TO RETURN", 240, 166, 8, P_PLUM2);
    }
}

const char *stealth3d_kit_hud(void) {
    return TextFormat("%s   %s %d/%d   %s %d%%", CFG.name, CFG.thing, got, CFG.need,
                      CFG.meter, (int)alert);
}
