#include "vehicle3d_kit.h"
#include "threed.h"
#include <stdio.h>
#include <string.h>

typedef struct { float x, y, z, ph; int type; bool alive, hit; } Obs;
typedef struct { float z, gx, gy; bool hit; } Gate;
typedef struct { float a, r, y, ph; bool alive; } SpaceObj;
typedef struct { float y, ty; int state; } Crate;
typedef struct { float y, ph, x; } Crusher;

static T3Pack pack;
static int mode, over, won, score, cells, chunks, lane, carried, deliv;
static float px, py, pz, dist, speed, timer, hp, energy, msg_t, intro_t, anim;
static float fire_cd, hurt_t, spawn_cd, switch_cd, shot_t, shot_x, shot_y, shot_z;
static float orb_a, orb_y, lift_y;
static char msg[80];
static Obs obs[26];
static Gate gates[5];
static SpaceObj debris[6], ast[12];
static Crate crates[4];
static Crusher crushers[3];

static const char *const NAME[5] = {
    "DUST RUN", "HULL DIVER", "MAG LEV", "ORBIT SCOOP", "TOWER LIFT"
};
static const char *const SUB[5] = {
    "CANYON 9 // HOVERBIKE", "TUBE 4 // BATHYAL RUN", "LINE 9 // EXPRESS",
    "RING 7 // SALVAGE", "SHAFT // NIGHT SHIFT"
};
static const char *const OBJ[5] = {
    "THREAD ROCK GATES. SCOOP CELLS.", "SHOOT MINES. KEEP THE HULL SEALED.",
    "SWITCH TRACKS AT THE FORKS.", "ORBIT THE PLANET. SCOOP SIX CHUNKS.",
    "GRAB FOUR CRATES. DELIVER THEM."
};
static const char *const DUR[5] = {
    "SURVIVE 75 SECONDS", "SURVIVE 70 SECONDS", "SURVIVE 60 SECONDS",
    "SIX CHUNKS IN 70 SECONDS", "FOUR CRATES IN 75 SECONDS"
};
static const char *const HINT[5] = {
    "ARROWS STEER  SPACE FIRE  R RESTART", "ARROWS STEER  SPACE FIRE  R RESTART",
    "L/R SWITCH  SPACE BOOST  R RESTART", "L/R ORBIT  UP/DOWN ALT  SPACE FIRE  R RESTART",
    "UP/DOWN RIDE  SPACE BOOST  ENTER GRAB  R RESTART"
};
static const char *const WIN[5] = {
    "CANYON CLEARED", "SURFACED", "EXPRESS ARRIVED", "SCOOP COMPLETE", "SHIFT DELIVERED"
};
static const char *const LOSE[5] = {
    "BIKE WRECKED", "HULL BREACH", "TRAIN STALLED", "ADRIFT", "SHAFT JAMMED"
};

static float rf(void) { return (float)(core_rnd() % 1000) * 0.001f; }
static float lane_x(int i) { return (float)(i - 1) * 3.2f; }
static void say(const char *s, float t) { snprintf(msg, sizeof msg, "%s", s); msg_t = t; }
static void bx(int s, float x, float y, float z, float w, float h, float d, Color c) {
    t3_box(pack.tex[s], x, y, z, w, h, d, 1.0f, c);
}

static void add_obs(float x, float y, float z, int type) {
    for (int i = 0; i < 26; i++) if (!obs[i].alive) {
        obs[i] = (Obs){ x, y, z, 0, type, true, false };
        return;
    }
}

static void setup(void) {
    memset(obs, 0, sizeof obs);
    memset(gates, 0, sizeof gates);
    memset(debris, 0, sizeof debris);
    memset(ast, 0, sizeof ast);
    memset(crates, 0, sizeof crates);
    memset(crushers, 0, sizeof crushers);
    px = py = pz = dist = anim = msg_t = fire_cd = hurt_t = 0;
    spawn_cd = switch_cd = shot_t = 0;
    hp = energy = 100;
    timer = (mode == 0 || mode == 4) ? 75.0f : mode == 2 ? 60.0f : 70.0f;
    intro_t = 3.4f; score = cells = chunks = deliv = 0;
    over = won = 0; lane = 1; carried = -1; msg[0] = 0;
    orb_a = 0; orb_y = 0.6f; lift_y = 1.2f;
    if (mode == 0) {
        speed = 11.5f;
        for (int i = 0; i < 5; i++)
            gates[i] = (Gate){ 16.0f + i * 14.0f, rf() * 3.2f - 1.6f, rf() * 1.5f - 0.5f, false };
    } else if (mode == 1) {
        speed = 8.8f;
    } else if (mode == 2) {
        speed = 16.0f; px = lane_x(lane);
    } else if (mode == 3) {
        for (int i = 0; i < 6; i++)
            debris[i] = (SpaceObj){ 0.5f + i * 1.047f, 8, -1.8f + (i % 3) * 1.8f, 0, true };
        for (int i = 0; i < 12; i++)
            ast[i] = (SpaceObj){ rf() * 6.283f, 4.5f + rf() * 5.5f, rf() * 5.4f - 2.7f, i * 0.55f, true };
        px = 8; py = orb_y; pz = 0;
    } else {
        crates[0] = (Crate){ 3.5f, 24, 0 };
        crates[1] = (Crate){ 9, 4, 0 };
        crates[2] = (Crate){ 16, 27, 0 };
        crates[3] = (Crate){ 22, 7, 0 };
        crushers[0] = (Crusher){ 11, 0, 0 };
        crushers[1] = (Crusher){ 18, 2.1f, 0 };
        crushers[2] = (Crusher){ 25, 4.2f, 0 };
    }
}

void vehicle3d_kit_init(int m) {
    mode = m < 0 || m > 4 ? 0 : m;
    setup();
}

static void shoot_obs(void) {
    if (fire_cd > 0 || energy < 6) return;
    energy -= 6; fire_cd = 0.22f;
    int best = -1; float bz = 34;
    for (int i = 0; i < 26; i++) if (obs[i].alive && obs[i].type == 0 && obs[i].z > 0.6f &&
        obs[i].z < bz && fabsf(obs[i].x - px) < 1.05f && fabsf(obs[i].y - py) < 1.0f) {
        best = i; bz = obs[i].z;
    }
    shot_t = 0.12f;
    if (best >= 0) {
        shot_x = obs[best].x; shot_y = obs[best].y; shot_z = obs[best].z;
        obs[best].alive = false; score += 20; c_sfx(SFX_SCORE);
    } else {
        shot_x = px; shot_y = py; shot_z = 20; c_sfx(SFX_TICK);
    }
}

static __attribute__((noinline)) void u01(Input in, float dt) {
    const int water = mode == 1;
    px = t3_clamp(px + (float)(in.right - in.left) * (water ? 3.5f : 4.5f) * dt,
                  water ? -2.25f : -2.55f, water ? 2.25f : 2.55f);
    py = t3_clamp(py + (float)(in.up - in.down) * (water ? 3.3f : 3.9f) * dt,
                  water ? -1.9f : -1.55f, water ? 1.9f : 2.1f);
    speed = water ? 8.8f + (70 - timer) * 0.08f : 11.5f + (75 - timer) * 0.14f;
    dist += speed * dt;
    score += (int)(speed * dt * 0.45f);
    energy = fminf(100, energy + 12 * dt);
    if (water && hp > 0) hp -= 0.55f * dt;
    if (in.action || in.action_down) shoot_obs();
    spawn_cd -= dt;
    if (spawn_cd <= 0) {
        spawn_cd = water ? 0.85f : 0.72f;
        add_obs(rf() * (water ? 4.2f : 5.2f) - (water ? 2.1f : 2.6f),
                rf() * (water ? 3.4f : 3.6f) - (water ? 1.7f : 1.55f),
                water ? 32 : 36, core_rnd() % (water ? 7 : 9) == 0 ? 1 : 0);
    }
    for (int i = 0; i < 26; i++) if (obs[i].alive) {
        Obs *o = &obs[i];
        o->z -= speed * dt;
        if (water) {
            o->x += sinf(anim * 1.6f + i) * dt * 0.35f;
            o->y += cosf(anim * 1.3f + i) * dt * 0.25f;
        } else if (o->type == 1) {
            o->y += sinf(anim * 2.5f + i) * dt * 0.35f;
        }
        if (o->z < -2) { o->alive = false; continue; }
        if (!o->hit && o->z < 1.5f && o->z > -0.8f &&
            fabsf(o->x - px) < 0.9f && fabsf(o->y - py) < 0.9f) {
            o->hit = true; o->alive = false;
            if (o->type == 1) {
                if (water) { hp = fminf(100, hp + 18); score += 15; }
                else { cells++; score += 30; energy = fminf(100, energy + 15); }
                c_sfx(SFX_COIN); say(water ? "HULL PATCHED" : "CELL ABSORBED", 1.0f);
            } else {
                hp -= 18; hurt_t = water ? 1.0f : 0.8f;
                c_shake(5); c_sfx(SFX_HIT); say(water ? "MINE HIT" : "ROCK STRIKE", 1.0f);
            }
        }
    }
    if (water) return;
    for (int i = 0; i < 5; i++) {
        Gate *g = &gates[i];
        g->z -= speed * dt;
        if (!g->hit && g->z < 1.3f && g->z > -1.2f &&
            (fabsf(px - g->gx) > 1.15f || fabsf(py - g->gy) > 1.05f)) {
            g->hit = true; hp -= 22; hurt_t = 0.9f;
            c_shake(7); c_sfx(SFX_HIT); say("GATE CLIPPED", 1.0f);
        }
        if (g->z < -4) {
            g->z += 70; g->gx = rf() * 3.2f - 1.6f;
            g->gy = rf() * 1.5f - 0.5f; g->hit = false;
        }
    }
}

static __attribute__((noinline)) void u2(Input in, float dt) {
    if (switch_cd > 0) switch_cd -= dt;
    if (switch_cd <= 0) {
        if (in.left && lane > 0) { lane--; switch_cd = 0.2f; c_sfx(SFX_TICK); }
        else if (in.right && lane < 2) { lane++; switch_cd = 0.2f; c_sfx(SFX_TICK); }
    }
    px += (lane_x(lane) - px) * fminf(1, dt * 10);
    int boost = (in.action || in.action_down) && energy > 1;
    speed = 16.0f + (60 - timer) * 0.15f;
    if (boost) { speed *= 1.25f; energy -= 18 * dt; }
    else energy = fminf(100, energy + 11 * dt);
    dist += speed * dt; score += (int)(speed * dt * 0.5f);
    spawn_cd -= dt;
    if (spawn_cd <= 0) {
        spawn_cd = 0.62f;
        add_obs(lane_x((int)(core_rnd() % 3)), 0.9f, 48, core_rnd() % 5 == 0 ? 1 : 0);
    }
    for (int i = 0; i < 26; i++) if (obs[i].alive) {
        Obs *o = &obs[i];
        o->z -= speed * dt;
        if (o->z < -3) { o->alive = false; continue; }
        if (!o->hit && o->z < 1.8f && o->z > -0.8f && fabsf(o->x - px) < 1.0f) {
            o->hit = true; o->alive = false;
            if (o->type == 1) {
                score += 40; energy = fminf(100, energy + 25);
                c_sfx(SFX_COIN); say("ENERGY GATE", 0.9f);
            } else {
                hp -= 20; hurt_t = 0.9f;
                c_shake(6); c_sfx(SFX_HIT); say("GATE HIT", 1.0f);
            }
        }
    }
}

static __attribute__((noinline)) void u3(Input in, float dt) {
    orb_a += (float)(in.right - in.left) * dt;
    orb_y = t3_clamp(orb_y + (float)(in.up - in.down) * 2.4f * dt, -3.2f, 3.2f);
    px = cosf(orb_a) * 8.0f; pz = sinf(orb_a) * 8.0f; py = orb_y;
    energy = fminf(100, energy + 10 * dt);
    if ((in.action || in.action_down) && fire_cd <= 0 && energy >= 6) {
        energy -= 6; fire_cd = 0.22f;
        int best = -1; float bd = 9;
        for (int i = 0; i < 12; i++) if (ast[i].alive) {
            float d = fabsf(t3_angle_diff(ast[i].a, orb_a));
            if (d < 0.42f && fabsf(ast[i].y - py) < 1.4f && d < bd) { best = i; bd = d; }
        }
        shot_t = 0.12f;
        if (best >= 0) {
            SpaceObj *a = &ast[best];
            shot_x = cosf(a->a) * a->r; shot_y = a->y; shot_z = sinf(a->a) * a->r;
            a->alive = false; score += 25; c_sfx(SFX_SCORE);
        } else {
            shot_x = px; shot_y = py; shot_z = pz; c_sfx(SFX_TICK);
        }
    }
    for (int i = 0; i < 6; i++) if (debris[i].alive) {
        float dx = cosf(debris[i].a) * debris[i].r - px;
        float dz = sinf(debris[i].a) * debris[i].r - pz;
        float dy = debris[i].y - py;
        if (dx * dx + dy * dy + dz * dz < 1.3f) {
            debris[i].alive = false; chunks++; score += 100;
            c_sfx(SFX_COIN); say("CHUNK SECURED", 1.4f);
        }
    }
    for (int i = 0; i < 12; i++) if (ast[i].alive) {
        SpaceObj *a = &ast[i];
        a->a += dt * (0.12f + 0.025f * i) * ((i & 1) ? 1 : -1);
        float dx = cosf(a->a) * a->r - px;
        float dz = sinf(a->a) * a->r - pz;
        float dy = a->y - py;
        if (hurt_t <= 0 && dx * dx + dy * dy + dz * dz < 1.15f) {
            hp -= 16; hurt_t = 0.9f; a->a += 2.4f;
            c_shake(5); c_sfx(SFX_HIT); say("ASTEROID HIT", 1.0f);
        }
    }
}

static __attribute__((noinline)) void u4(Input in, float dt) {
    int boost = (in.action || in.action_down) && energy > 1;
    lift_y += (float)(in.up - in.down) * 5.5f * dt;
    if (boost) { lift_y += 4.5f * dt; energy -= 24 * dt; }
    else energy = fminf(100, energy + 16 * dt);
    lift_y = t3_clamp(lift_y, 0.4f, 30.0f);
    if (in.confirm) {
        if (carried >= 0) {
            if (fabsf(lift_y - crates[carried].ty) < 1.2f) {
                crates[carried].state = 2; carried = -1; deliv++;
                score += 100; c_sfx(SFX_LEVEL); say("CRATE DELIVERED", 1.2f);
            } else { c_sfx(SFX_TICK); say("WRONG FLOOR", 0.8f); }
        } else {
            for (int i = 0; i < 4; i++) if (crates[i].state == 0 &&
                fabsf(lift_y - crates[i].y) < 1.2f) {
                crates[i].state = 1; carried = i; score += 20;
                c_sfx(SFX_COIN); say("CRATE SECURED", 1.0f); break;
            }
        }
    }
    for (int i = 0; i < 3; i++) {
        Crusher *c = &crushers[i];
        c->x = sinf(anim * 1.5f + c->ph) * 2.2f;
        if (hurt_t <= 0 && fabsf(c->y - lift_y) < 1.05f && fabsf(c->x) < 1.45f) {
            hp -= 15; hurt_t = 1.0f;
            lift_y = t3_clamp(lift_y + (lift_y < c->y ? -1.1f : 1.1f), 0.4f, 30.0f);
            c_shake(5); c_sfx(SFX_HIT); say("CRUSHER", 1.0f);
        }
    }
}

void vehicle3d_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) vehicle3d_kit_init(mode);
        return;
    }
    if (in.restart) { vehicle3d_kit_init(mode); return; }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.action || in.confirm) intro_t = 0;
        return;
    }
    if (dt > 0.1f) dt = 0.1f;
    anim += dt;
    if (msg_t > 0) msg_t -= dt;
    if (fire_cd > 0) fire_cd -= dt;
    if (hurt_t > 0) hurt_t -= dt;
    if (shot_t > 0) shot_t -= dt;
    timer -= dt;
    if (mode < 2) u01(in, dt);
    else if (mode == 2) u2(in, dt);
    else if (mode == 3) u3(in, dt);
    else u4(in, dt);
    if (hp <= 0 && !won) {
        hp = 0; over = 1; c_sfx(SFX_GAME_OVER); return;
    }
    if (!won && ((mode == 3 && chunks >= 6) || (mode == 4 && deliv >= 4))) {
        won = 1; c_sfx(SFX_LEVEL); return;
    }
    if (timer <= 0) {
        timer = 0;
        if (mode >= 3) { over = 1; c_sfx(SFX_GAME_OVER); }
        else { won = 1; c_sfx(SFX_LEVEL); }
    }
}

static __attribute__((noinline)) void ring_z(float z, float r, Color c) {
    for (int i = 0; i < 12; i++) {
        float a = i * (T3_PI / 6.0f), b = a + T3_PI / 6.0f;
        DrawLine3D((Vector3){ cosf(a) * r, sinf(a) * r, z },
                   (Vector3){ cosf(b) * r, sinf(b) * r, z }, c);
    }
}

static __attribute__((noinline)) void draw_bike(Color a, Color b) {
    DrawCube((Vector3){ px, py - 0.32f, 0.15f }, 0.85f, 0.32f, 1.65f, a);
    DrawCube((Vector3){ px, py - 0.2f, 1.02f }, 0.42f, 0.26f, 0.55f, b);
    DrawCube((Vector3){ px, py - 0.42f, -0.35f }, 1.5f, 0.16f, 0.9f, a);
    DrawCube((Vector3){ px - 0.62f, py - 0.38f, -0.05f }, 0.2f, 0.24f, 1.25f, b);
    DrawCube((Vector3){ px + 0.62f, py - 0.38f, -0.05f }, 0.2f, 0.24f, 1.25f, b);
    DrawSphere((Vector3){ px, py - 0.46f, -0.82f }, 0.18f, P_BUTTER);
}

static __attribute__((noinline)) void draw_sub(Color a, Color b) {
    DrawCube((Vector3){ px, py - 0.15f, 0.25f }, 0.72f, 0.58f, 1.8f, a);
    DrawCube((Vector3){ px, py - 0.1f, 1.18f }, 0.48f, 0.4f, 0.45f, b);
    DrawCube((Vector3){ px, py - 0.18f, -0.4f }, 1.7f, 0.12f, 0.7f, a);
    DrawCube((Vector3){ px, py + 0.12f, -0.35f }, 0.25f, 0.5f, 0.8f, b);
    DrawSphere((Vector3){ px, py - 0.1f, 1.45f }, 0.09f, P_BUTTER);
}

static __attribute__((noinline)) void draw_train(Color a, Color b) {
    for (int i = 0; i < 2; i++) {
        float z = -1.7f - i * 3.1f;
        DrawCube((Vector3){ px, 0.95f, z }, 1.5f, 1.0f, 2.9f, a);
        DrawCube((Vector3){ px, 1.15f, z + 1.47f }, 1.25f, 0.45f, 0.06f, b);
        DrawCubeWires((Vector3){ px, 0.95f, z }, 1.55f, 1.05f, 2.95f, P_CREAM);
        DrawSphere((Vector3){ px, 0.8f, z + 1.5f }, 0.09f, P_BUTTER);
    }
}

static __attribute__((noinline)) void draw_skiff(Color a, Color b) {
    float ca = cosf(orb_a), sa = sinf(orb_a);
    DrawCube((Vector3){ px, py, pz }, 0.72f, 0.34f, 1.05f, a);
    DrawCube((Vector3){ px - sa * 0.9f, py - 0.03f, pz + ca * 0.9f }, 0.42f, 0.2f, 0.6f, b);
    DrawCube((Vector3){ px, py - 0.08f, pz }, 1.65f, 0.1f, 0.45f, b);
    DrawSphere((Vector3){ px + sa * 0.95f, py, pz - ca * 0.95f }, 0.16f, P_BUTTER);
}

static __attribute__((noinline)) void draw_lift(Color a, Color b) {
    DrawCube((Vector3){ 0, lift_y, 0 }, 2.5f, 0.22f, 2.5f, a);
    DrawCubeWires((Vector3){ 0, lift_y, 0 }, 2.55f, 0.25f, 2.55f, P_CREAM);
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
            DrawCube((Vector3){ sx * 1.15f, lift_y + 0.8f, sz * 1.15f }, 0.1f, 1.6f, 0.1f, b);
    DrawSphere((Vector3){ 0, lift_y - 0.42f, 0 }, 0.28f, energy > 10 ? P_BUTTER : P_ROSE);
    DrawLine3D((Vector3){ 1.1f, 32, 1.1f }, (Vector3){ 1.1f, lift_y + 1.55f, 1.1f },
               (Color){ 90, 84, 70, 255 });
}

static __attribute__((noinline)) void d0(Color acc, Color acc2) {
    t3_floor(pack.tex[0], 0, 16, 34, 60, 2.0f, (Color){ 255, 208, 168, 255 });
    float off = fmodf(dist, 6.0f);
    for (int i = 0; i < 9; i++) {
        float z = -6 + i * 6 - off;
        float h = 6.0f + (i % 3) * 1.4f;
        bx(1, -4.9f, 0, z, 2.4f, h, 6.2f, (Color){ 255, 190, 148, 255 });
        bx(1, 4.9f, 0, z, 2.4f, h, 6.2f, (Color){ 235, 170, 138, 255 });
    }
    DrawCube((Vector3){ 0, 0.03f, 6 }, 0.06f, 0.02f, 30, acc2);
    for (int i = 0; i < 5; i++) {
        Gate *g = &gates[i];
        if (g->z < -3 || g->z > 34) continue;
        Color gc = g->hit ? (Color){ 220, 110, 122, 255 } : (Color){ 235, 180, 120, 255 };
        bx(2, g->gx, g->gy + 1.05f, g->z, 6.4f, 5.0f, 0.55f, gc);
        float bh = g->gy - 1.05f + 3.0f;
        if (bh > 0.05f) bx(2, g->gx, -3.0f, g->z, 6.4f, bh, 0.55f, gc);
        float lw = g->gx - 1.15f + 3.0f;
        if (lw > 0.05f) bx(2, (-3.0f + g->gx - 1.15f) * 0.5f, g->gy - 1.05f, g->z,
                          lw, 2.1f, 0.55f, gc);
        float rw = 3.0f - g->gx - 1.15f;
        if (rw > 0.05f) bx(2, (g->gx + 1.15f + 3.0f) * 0.5f, g->gy - 1.05f, g->z,
                          rw, 2.1f, 0.55f, gc);
        DrawCubeWires((Vector3){ g->gx, g->gy, g->z }, 2.3f, 2.1f, 0.65f, acc);
    }
    for (int i = 0; i < 26; i++) if (obs[i].alive) {
        Obs *o = &obs[i];
        if (o->z < -2 || o->z > 36) continue;
        if (o->type == 1) {
            float p = 0.38f + sinf(anim * 4 + i) * 0.07f;
            DrawCube((Vector3){ o->x, o->y, o->z }, p, p, p, P_BUTTER);
            DrawCubeWires((Vector3){ o->x, o->y, o->z }, p + 0.08f, p + 0.08f, p + 0.08f, P_CREAM);
        } else {
            bx(1, o->x - 0.5f, o->y - 0.5f, o->z, 1, 1, 1, (Color){ 190, 138, 118, 255 });
            DrawCubeWires((Vector3){ o->x, o->y, o->z }, 1.02f, 1.02f, 1.02f, P_ROSE);
        }
    }
    draw_bike(acc, acc2);
    if (shot_t > 0) DrawLine3D((Vector3){ px, py - 0.1f, 0.9f },
                               (Vector3){ shot_x, shot_y, shot_z }, P_BUTTER);
}

static __attribute__((noinline)) void d1(Color acc, Color acc2) {
    float off = fmodf(dist, 7.0f);
    for (int i = 0; i < 7; i++) {
        float z = -5 + i * 7 - off;
        bx(0, -3.1f, -3.4f, z, 0.5f, 6.8f, 7.2f, (Color){ 150, 215, 220, 255 });
        bx(0, 3.1f, -3.4f, z, 0.5f, 6.8f, 7.2f, (Color){ 140, 205, 215, 255 });
        bx(1, 0, 3.0f, z, 6.7f, 0.45f, 7.2f, (Color){ 170, 225, 230, 255 });
        bx(1, 0, -3.4f, z, 6.7f, 0.45f, 7.2f, (Color){ 130, 190, 200, 255 });
        ring_z(z, 3.15f, acc);
    }
    for (int i = 0; i < 26; i++) if (obs[i].alive) {
        Obs *o = &obs[i];
        if (o->z < -2 || o->z > 34) continue;
        if (o->type == 0) {
            DrawSphere((Vector3){ o->x, o->y, o->z }, 0.4f, (Color){ 24, 26, 32, 255 });
            for (int k = 0; k < 3; k++) {
                float aa = k * 2.094f + anim * 1.4f;
                DrawLine3D((Vector3){ o->x, o->y, o->z },
                           (Vector3){ o->x + cosf(aa) * 0.62f, o->y + sinf(aa) * 0.62f, o->z }, P_ROSE);
            }
        } else {
            DrawSphere((Vector3){ o->x, o->y, o->z }, 0.34f, P_MINT);
            DrawSphere((Vector3){ o->x + 0.15f, o->y + 0.25f, o->z }, 0.09f, P_CREAM);
        }
    }
    draw_sub(acc, acc2);
    if (shot_t > 0) DrawLine3D((Vector3){ px, py - 0.1f, 1.4f },
                               (Vector3){ shot_x, shot_y, shot_z }, P_BUTTER);
}

static __attribute__((noinline)) void d2(Color acc, Color acc2) {
    t3_floor(pack.tex[0], 0, 18, 34, 64, 2.0f, (Color){ 205, 185, 220, 255 });
    float off = fmodf(dist, 4.0f);
    for (int i = 0; i < 9; i++) {
        float z = -6 + i * 4 - off;
        DrawCube((Vector3){ 0, 0.09f, z }, 10.0f, 0.08f, 0.16f, (Color){ 70, 58, 80, 255 });
    }
    for (int l = 0; l < 3; l++)
        DrawCube((Vector3){ lane_x(l), 0.16f, 20 }, 0.1f, 0.06f, 48, l == lane ? acc : P_PLUM2);
    float off8 = fmodf(dist, 8.0f);
    for (int i = 0; i < 4; i++) {
        float z = -5 + i * 8 - off8;
        bx(1, -5.6f, 0, z, 0.6f, 6.0f, 0.5f, (Color){ 210, 190, 225, 255 });
        bx(1, 5.6f, 0, z, 0.6f, 6.0f, 0.5f, (Color){ 210, 190, 225, 255 });
        DrawCube((Vector3){ 0, 5.9f, z }, 11.4f, 0.3f, 0.5f, acc);
    }
    for (int i = 0; i < 26; i++) if (obs[i].alive) {
        Obs *o = &obs[i];
        if (o->z < -3 || o->z > 48) continue;
        if (o->type == 0) {
            bx(2, o->x - 1.0f, 0.4f, o->z, 2.0f, 1.9f, 0.5f, (Color){ 230, 150, 176, 255 });
            DrawCubeWires((Vector3){ o->x, 1.35f, o->z }, 2.05f, 1.95f, 0.6f, P_CREAM);
        } else {
            DrawSphere((Vector3){ o->x, 0.95f, o->z }, 0.36f, P_BUTTER);
            for (int k = 0; k < 6; k++) {
                float a = k * 1.047f + anim * 2;
                DrawCube((Vector3){ o->x + cosf(a) * 0.7f, 0.95f + sinf(a) * 0.7f, o->z },
                         0.11f, 0.11f, 0.11f, acc2);
            }
        }
    }
    draw_train(acc, acc2);
}

static __attribute__((noinline)) void d3(Color acc, Color acc2) {
    for (int i = 0; i < 26; i++) {
        float a = i * 2.399f;
        DrawSphere((Vector3){ cosf(a) * 58, sinf(a * 1.7f) * 30, sinf(a) * 58 },
                   0.18f, (i % 4) ? P_CREAM2 : acc);
    }
    DrawSphere((Vector3){ 0, 0, 0 }, 2.7f, (Color){ 56, 92, 124, 255 });
    DrawSphereWires((Vector3){ 0, 0, 0 }, 2.72f, 8, 12, (Color){ 100, 160, 180, 255 });
    for (int i = 0; i < 6; i++) {
        float a = i * 1.047f + anim * 0.02f;
        float x = cosf(a) * 12.5f, z = sinf(a) * 12.5f;
        bx(1, x - 1.4f, -0.4f + sinf(a * 2) * 0.8f, z - 0.7f, 2.8f, 0.8f, 1.4f,
           (Color){ 190, 185, 165, 255 });
    }
    for (int i = 0; i < 6; i++) if (debris[i].alive) {
        float x = cosf(debris[i].a) * debris[i].r;
        float z = sinf(debris[i].a) * debris[i].r;
        float y = debris[i].y;
        bx(2, x - 0.45f, y - 0.45f, z - 0.45f, 0.9f, 0.9f, 0.9f, (Color){ 255, 220, 150, 255 });
        DrawSphere((Vector3){ x, y, z }, 0.22f, P_BUTTER);
    }
    for (int i = 0; i < 12; i++) if (ast[i].alive) {
        float x = cosf(ast[i].a) * ast[i].r;
        float z = sinf(ast[i].a) * ast[i].r;
        float y = ast[i].y;
        bx(1, x - 0.5f, y - 0.5f, z - 0.5f, 1.0f, 1.0f, 1.0f, (Color){ 145, 140, 135, 255 });
        DrawCubeWires((Vector3){ x, y, z }, 1.02f, 1.02f, 1.02f, (Color){ 190, 180, 170, 255 });
    }
    draw_skiff(acc, acc2);
    if (shot_t > 0) DrawLine3D((Vector3){ px, py, pz },
                               (Vector3){ shot_x, shot_y, shot_z }, P_BUTTER);
}

static __attribute__((noinline)) void d4(Color acc, Color acc2) {
    t3_floor(pack.tex[0], 0, 0, 9, 9, 2.0f, (Color){ 210, 205, 190, 255 });
    bx(1, -4.0f, 0, 0, 0.5f, 34, 8.6f, (Color){ 205, 200, 185, 255 });
    bx(1, 0, 0, -4.2f, 8.5f, 34, 0.5f, (Color){ 190, 185, 170, 255 });
    for (int i = 0; i < 6; i++) {
        float y = 1.0f + i * 5.0f;
        bx(3, 0, y, -3.7f, 8.2f, 0.28f, 1.2f, (Color){ 225, 218, 198, 255 });
        DrawCube((Vector3){ 0, y + 0.16f, -3.1f }, 6.0f, 0.03f, 0.05f, acc2);
    }
    bx(3, -3.9f, 0, 0, 0.2f, 32, 8.0f, (Color){ 200, 195, 180, 255 });
    DrawCube((Vector3){ 0, 15.5f, 2.9f }, 0.05f, 31, 0.05f, acc);
    for (int i = 0; i < 4; i++) {
        Crate *c = &crates[i];
        float cy = c->state == 1 ? lift_y + 0.9f : c->state == 2 ? c->ty + 0.3f : c->y;
        if (c->state != 2) DrawCubeWires((Vector3){ 0, c->ty + 0.3f, 0 }, 1.3f, 1.3f, 1.3f, P_MINT);
        bx(2, -0.55f, cy - 0.55f, -0.55f, 1.1f, 1.1f, 1.1f,
           c->state == 2 ? (Color){ 180, 210, 180, 255 } : (Color){ 255, 225, 160, 255 });
        DrawCubeWires((Vector3){ 0, cy, 0 }, 1.12f, 1.12f, 1.12f, P_CREAM);
    }
    for (int i = 0; i < 3; i++) {
        Crusher *c = &crushers[i];
        DrawCube((Vector3){ c->x, c->y, 0 }, 3.1f, 1.2f, 3.1f, (Color){ 92, 70, 64, 255 });
        DrawCubeWires((Vector3){ c->x, c->y, 0 }, 3.15f, 1.25f, 3.15f, P_ROSE);
        DrawLine3D((Vector3){ -4, c->y, 0 }, (Vector3){ c->x, c->y, 0 }, P_PLUM2);
    }
    draw_lift(acc, acc2);
}

static const char *statline(void) {
    switch (mode) {
    case 0: return TextFormat("HULL %d  CELLS %d  TIME %d", (int)hp, cells, (int)timer);
    case 1: return TextFormat("HULL %d  SCORE %d  TIME %d", (int)hp, score, (int)timer);
    case 2: return TextFormat("LINE %d  SCORE %d  TIME %d", lane + 1, score, (int)timer);
    case 3: return TextFormat("CHUNKS %d/6  TIME %d", chunks, (int)timer);
    default: return TextFormat("CRATES %d/4  TIME %d", deliv, (int)timer);
    }
}

static __attribute__((noinline)) void draw_hud(Color acc, Color acc2) {
    c_rect(0, 0, SCREEN_W, 32, (Color){ 10, 9, 14, 236 });
    c_rect(0, 32, SCREEN_W, 2, acc);
    c_text_scale(NAME[mode], 6, 5, 1, P_CREAM);
    c_text_scale(statline(), 6, 18, 1, acc2);
    c_bar(400, 5, 68, 5, (mode == 2 || mode == 4) ? energy / 100.0f : hp / 100.0f,
          (mode == 2 || mode == 4) ? P_BUTTER : hp > 30 ? P_MINT : P_ROSE,
          (Color){ 36, 30, 34, 255 });
    c_rect(0, 248, SCREEN_W, 22, (Color){ 8, 7, 12, 210 });
    c_text_scale(HINT[mode], 6, 256, 1, acc2);
    if (msg_t > 0) {
        c_rect(110, 40, 260, 20, (Color){ 12, 10, 16, 220 });
        c_text_center(msg, 240, 46, 8, P_CREAM);
    }
    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 7, 12, 242 });
        c_rect(40, 46, 400, 2, acc);
        c_text_center_scale(NAME[mode], 240, 58, 3, P_CREAM);
        c_text_center(SUB[mode], 240, 94, 12, acc);
        c_text_center(OBJ[mode], 240, 122, 8, acc2);
        c_text_center(DUR[mode], 240, 142, 8, P_PLUM2);
        c_text_center(HINT[mode], 240, 174, 8, P_BUTTER);
        c_text_center("ENTER START", 240, 206, 8, P_MINT);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 7, 12, 232 });
        c_rect(82, 62, 316, 146, P_CREAM);
        c_rect_lines(82, 62, 316, 146, 3, P_PLUM);
        c_text_center(won ? WIN[mode] : LOSE[mode], 240, 78, 20, won ? P_SAGE : P_ROSE);
        c_text_center(statline(), 240, 114, 8, P_PLUM2);
        c_text_center(won ? "RUN COMPLETE" : "RUN ENDED", 240, 136, 8, P_PLUM);
        c_text_center("R OR ENTER TO RUN AGAIN", 240, 170, 8, P_PLUM2);
    }
}

void vehicle3d_kit_draw(void) {
    t3_pack_load(&pack, 1);
    Color bg1, bg2, acc, acc2;
    if (mode == 0) { bg1 = (Color){ 30, 16, 14, 255 }; bg2 = (Color){ 92, 44, 28, 255 }; acc = P_BUTTER; acc2 = P_PEACH; }
    else if (mode == 1) { bg1 = (Color){ 4, 16, 26, 255 }; bg2 = (Color){ 8, 48, 56, 255 }; acc = P_SKY; acc2 = P_MINT; }
    else if (mode == 2) { bg1 = (Color){ 16, 8, 26, 255 }; bg2 = (Color){ 52, 22, 58, 255 }; acc = P_LAVENDER; acc2 = P_ROSE; }
    else if (mode == 3) { bg1 = (Color){ 3, 5, 14, 255 }; bg2 = (Color){ 10, 14, 34, 255 }; acc = P_BUTTER; acc2 = P_SKY; }
    else { bg1 = (Color){ 14, 12, 10, 255 }; bg2 = (Color){ 40, 32, 22, 255 }; acc = P_SAGE; acc2 = P_BUTTER; }
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, bg1, bg2);

    Camera3D cam = { 0 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.projection = CAMERA_PERSPECTIVE;
    if (mode == 0) {
        cam.position = (Vector3){ px * 0.55f, 2.6f + py * 0.4f, -6.0f };
        cam.target = (Vector3){ px * 0.8f, py * 0.8f, 14 };
        cam.fovy = 72;
    } else if (mode == 1) {
        cam.position = (Vector3){ px * 0.55f, 1.3f + py * 0.5f, -5.2f };
        cam.target = (Vector3){ px * 0.8f, py * 0.8f, 14 };
        cam.fovy = 76;
    } else if (mode == 2) {
        cam.position = (Vector3){ px * 0.45f, 3.8f, -10.5f };
        cam.target = (Vector3){ px * 0.75f, 0.9f, 12 };
        cam.fovy = 68;
    } else if (mode == 3) {
        float ca = cosf(orb_a), sa = sinf(orb_a);
        cam.position = (Vector3){ px + ca * 3.0f + sa * 6.0f, py + 2.8f, pz + sa * 3.0f - ca * 6.0f };
        cam.target = (Vector3){ px - sa * 3.5f, py, pz + ca * 3.5f };
        cam.fovy = 68;
    } else {
        cam.position = (Vector3){ 12.5f, lift_y + 6.0f, 13.5f };
        cam.target = (Vector3){ 0, lift_y + 1.0f, 0 };
        cam.fovy = 55;
    }

    BeginMode3D(cam);
    if (mode == 0) d0(acc, acc2);
    else if (mode == 1) d1(acc, acc2);
    else if (mode == 2) d2(acc, acc2);
    else if (mode == 3) d3(acc, acc2);
    else d4(acc, acc2);
    EndMode3D();

    draw_hud(acc, acc2);
}

const char *vehicle3d_kit_hud(void) { return statline(); }
