#include "combat3d_kit.h"
#include "threed.h"
#include <string.h>

#define FMAX 14
#define OMAX 24
#define PMAX 6

typedef struct { float x, z, hp, spd, fire; signed char type; bool alive; } Foe;
typedef struct { float x, y, z, vx, vz, life, dmg; signed char tgt; } Orb;
typedef struct { float x, z; signed char type; bool alive; } Pick;
typedef struct { float x, z; signed char on; } Lamp;
typedef struct { signed short x, z, w, d; } Wall;

static T3Pack pack;
static Foe foes[FMAX];
static Orb orbs[OMAX];
static Pick picks[PMAX];
static Lamp lamps[3];
static float px, pz, yaw, health, fire_cd, hurt_t, intro_t, anim;
static float obj_hp, game_t, spawn_t, repel_t, drone_x;
static int mode, over, won, obj_hit, exit_open;

static const char *const TN[5] = { "ASHFALL", "TIDE BREAK", "STATIC SAINT", "GLASS WARDEN", "LAST LAMP" };
static const char *const CH[5] = { "CINDER", "MARLOW", "SAINT-7", "WREN", "IVY" };
static const char *const OBJ[5] = {
    "Hold the brazier 75 seconds.",
    "Shoot 3 valves, reach the gate.",
    "Protect the drone to the gate.",
    "Keep the crystal 70 seconds.",
    "Light 3 lamps, reach the exit."
};
static const char *const OL[5] = { "FIRE", "VALVES", "DRONE", "CRYSTAL", "LAMPS" };
static const char *const END[2][5] = {
    { "THE FIRE HOLDS", "THE TIDE RECEDES", "DRONE GETS THROUGH", "THE GLASS SINGS", "THREE LAMPS BURN" },
    { "BRAZIER DIES", "DROWNED", "ESCORT LOST", "THE CRYSTAL SHATTERS", "DARK TAKES YOU" }
};
static const Color AC[5] = { { 236, 138, 82, 255 }, { 92, 194, 202, 255 }, { 186, 158, 238, 255 },
                             { 122, 194, 240, 255 }, { 236, 194, 102, 255 } };
static const Color FLOOR[5] = { { 255, 214, 186, 255 }, { 142, 198, 204, 255 }, { 202, 196, 222, 255 },
                                { 208, 214, 236, 255 }, { 86, 82, 94, 255 } };
static const Color WALL[5] = { { 188, 118, 98, 255 }, { 105, 150, 160, 255 }, { 148, 138, 178, 255 },
                               { 172, 178, 208, 255 }, { 70, 64, 82, 255 } };
static const float RW[5] = { 10.2f, 4.7f, 12.7f, 10.3f, 10.8f };
static const float RD[5] = { 10.2f, 11.4f, 5.2f, 10.3f, 10.8f };
static const float SX[5] = { 0, 0, -10, 0, 0 }, SZ[5] = { 8, 10, 3.6f, 8, 9 };
static const float SY[5] = { -1.5708f, -1.5708f, 0, -1.5708f, -1.5708f };
static const float PP[5][4] = { { -7, 2, 7, -2 }, { -2, 8, 2, -8 }, { -11, 4, 0, -4 },
                                { -8, 0, 8, 0 }, { 9, -8, -9, 2 } };
static const Wall WL[5][8] = {
    { { -55, -55, 13, 13 }, { 55, -55, 13, 13 }, { -55, 55, 13, 13 }, { 55, 55, 13, 13 } },
    { { 0 } },
    { { -55, -36, 14, 14 }, { 55, -36, 14, 14 }, { -55, 36, 14, 14 }, { 55, 36, 14, 14 } },
    { { -58, -58, 15, 15 }, { 58, -58, 15, 15 }, { -58, 58, 15, 15 }, { 58, 58, 15, 15 } },
    { { -69, 60, 79, 4 }, { 69, 60, 79, 4 }, { -74, 10, 69, 4 }, { 59, 10, 99, 4 },
      { -59, -40, 99, 4 }, { 74, -40, 69, 4 }, { -75, 38, 4, 36 }, { 35, -61, 4, 38 } }
};
static const unsigned char WN[5] = { 4, 0, 4, 4, 8 };
static const float CAP[5] = { 12, 7, 8, 9, 0 }, GAP[5] = { 1.9f, 1.45f, 2.1f, 2.25f, 1 };
static const float HP[5] = { 1, 1, 4, 2, 1 }, STOP[5] = { 1.9f, 1.2f, 1.6f, 6.2f, 1.2f };
static const Lamp LV[3] = { { -4.65f, -6, 0 }, { 4.65f, 0, 0 }, { -4.65f, 6, 0 } };
static const Lamp LL[3] = { { -8, 7, 0 }, { 8, 0, 0 }, { -7, -7, 0 } };

static bool blocked(float x, float z) {
    if (x < -RW[mode] + 0.35f || x > RW[mode] - 0.35f ||
        z < -RD[mode] + 0.35f || z > RD[mode] - 0.35f) return true;
    for (int i = 0; i < WN[mode]; i++) {
        const Wall *w = &WL[mode][i];
        if (fabsf(x - w->x * 0.1f) < w->w * 0.05f + 0.38f &&
            fabsf(z - w->z * 0.1f) < w->d * 0.05f + 0.38f) return true;
    }
    if ((mode == 0 || mode == 3) && t3_dist2(x, z, 0, 0) < (mode == 0 ? 2.4f : 2.9f)) return true;
    return false;
}

static Foe *spawn_foe(int type, float x, float z, float hp) {
    for (int i = 0; i < FMAX; i++) if (!foes[i].alive) {
        Foe *f = &foes[i];
        memset(f, 0, sizeof *f);
        f->x = x; f->z = z; f->hp = hp; f->type = (signed char)type; f->alive = true;
        f->spd = 1.0f + (float)(core_rnd() % 70) * 0.008f;
        f->fire = 0.6f + (float)(core_rnd() % 100) * 0.01f;
        return f;
    }
    return NULL;
}

static int alive_count(void) {
    int n = 0;
    for (int i = 0; i < FMAX; i++) if (foes[i].alive) n++;
    return n;
}

static void edge_pos(float *x, float *z) {
    int s = (int)(core_rnd() % 4);
    float t = (float)(core_rnd() % 200) * 0.1f - 10.0f;
    *x = s == 0 ? -9.5f : s == 1 ? 9.5f : t;
    *z = s == 2 ? -9.5f : s == 3 ? 9.5f : t;
}

static void eel_pos(float *x, float *z) {
    *x = (float)(core_rnd() % 84) * 0.1f - 4.2f;
    *z = core_rnd() & 1 ? 10.8f : -10.8f;
    if (core_rnd() & 1) { float t = *x; *x = *z > 0 ? 4.2f : -4.2f; *z = t; }
}

static void hurt_player(float dmg, float shake) {
    if (hurt_t > 0) return;
    health -= dmg;
    hurt_t = 0.72f;
    c_shake(shake);
    c_sfx(SFX_HIT);
}

static void move_to(Foe *f, float tx, float tz, float dt, float stop) {
    float dx = tx - f->x, dz = tz - f->z, d = sqrtf(dx * dx + dz * dz) + 0.001f;
    if (d > stop) { f->x += dx / d * f->spd * dt; f->z += dz / d * f->spd * dt; }
}

static void orb_fire(float x, float z, float tx, float tz, float spd, int tgt, float dmg) {
    for (int i = 0; i < OMAX; i++) if (orbs[i].life <= 0) {
        float dx = tx - x, dz = tz - z, d = sqrtf(dx * dx + dz * dz) + 0.001f;
        orbs[i] = (Orb){ x, 1.25f, z, dx / d * spd, dz / d * spd, 6.0f, dmg, (signed char)tgt };
        return;
    }
}

static void shoot(void) {
    if (fire_cd > 0) return;
    fire_cd = mode == 2 ? 0.95f : mode == 4 ? 0.30f : 0.22f;
    float cy = cosf(yaw), sy = sinf(yaw);
    if (mode == 1) for (int i = 0; i < 3; i++) if (!lamps[i].on) {
        float dx = lamps[i].x - px, dz = lamps[i].z - pz;
        float fwd = dx * cy + dz * sy;
        if (fwd > 0 && fwd < 24.0f && fabsf(dx * sy - dz * cy) < fwd * 0.30f) {
            lamps[i].on = 1; obj_hit++; c_sfx(SFX_CONFIRM);
            if (obj_hit >= 3) { exit_open = 1; c_sfx(SFX_LEVEL); }
            return;
        }
    }
    float dmg = mode == 2 ? 6.0f : 1.0f, bd2 = 576.0f;
    int tgt = -1;
    for (int i = 0; i < FMAX; i++) if (foes[i].alive) {
        float dx = foes[i].x - px, dz = foes[i].z - pz;
        float fwd = dx * cy + dz * sy;
        if (fwd > 0 && fwd < 24.0f && fabsf(dx * sy - dz * cy) < fwd * 0.26f) {
            float d2 = dx * dx + dz * dz;
            if (d2 < bd2) { bd2 = d2; tgt = i; }
        }
    }
    if (tgt >= 0) {
        Foe *f = &foes[tgt];
        if (f->type == 9) {
            repel_t = 2.8f;
            float dx = f->x - px, dz = f->z - pz, d = sqrtf(dx * dx + dz * dz) + 0.001f;
            f->x += dx / d * 4.0f; f->z += dz / d * 4.0f; c_sfx(SFX_HIT);
        } else {
            f->hp -= dmg;
            if (f->hp <= 0) { f->alive = false; c_sfx(SFX_SCORE); }
            else c_sfx(SFX_HIT);
        }
    } else c_sfx(SFX_TICK);
}
static void setup(void) {
    memset(foes, 0, sizeof foes); memset(orbs, 0, sizeof orbs);
    memset(picks, 0, sizeof picks); memset(lamps, 0, sizeof lamps);
    health = 100; obj_hp = 100; fire_cd = hurt_t = anim = 0;
    intro_t = 3.0f; game_t = 0; spawn_t = 0.6f; repel_t = 0; drone_x = -9;
    over = won = obj_hit = exit_open = 0;
    px = SX[mode]; pz = SZ[mode]; yaw = SY[mode];
    for (int i = 0; i < 2; i++) {
        picks[i] = (Pick){ PP[mode][i * 2], PP[mode][i * 2 + 1], (signed char)i, true };
    }
    if (mode == 1) memcpy(lamps, LV, sizeof lamps);
    if (mode == 4) {
        memcpy(lamps, LL, sizeof lamps);
        Foe *f = spawn_foe(9, -9, -8, 999);
        if (f) f->spd = 1.25f;
    }
}

void combat3d_kit_init(int m) { mode = m < 0 || m > 4 ? 0 : m; setup(); }

static void update_orbs(float dt) {
    for (int i = 0; i < OMAX; i++) if (orbs[i].life > 0) {
        Orb *o = &orbs[i];
        o->x += o->vx * dt; o->z += o->vz * dt; o->life -= dt;
        float tx = px, tz = pz, r = 0.62f;
        if (o->tgt == 1) { tx = 0; tz = 0; r = 1.15f; }
        else if (o->tgt == 2) { tx = drone_x; tz = 0; r = 1.05f; }
        if (t3_dist2(o->x, o->z, tx, tz) < r * r) {
            o->life = 0;
            if (o->tgt == 0) {
                if (hurt_t <= 0) { health -= o->dmg; hurt_t = 0.6f; c_shake(4); c_sfx(SFX_HIT); }
            } else { obj_hp -= o->dmg; c_shake(2); c_sfx(SFX_HIT); }
        } else if (o->x < -14 || o->x > 14 || o->z < -14 || o->z > 14) o->life = 0;
    }
}

void combat3d_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) combat3d_kit_init(mode);
        return;
    }
    if (in.restart) { combat3d_kit_init(mode); return; }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.action || in.confirm) intro_t = 0;
        return;
    }
    anim += dt; game_t += dt;
    if (fire_cd > 0) fire_cd -= dt;
    if (hurt_t > 0) hurt_t -= dt;
    if (repel_t > 0) repel_t -= dt;

    yaw += ((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 2.2f * dt;
    float fwd = (float)((in.up ? 1 : 0) - (in.down ? 1 : 0));
    if (fwd != 0) {
        float dx = cosf(yaw) * fwd * 3.0f * dt, dz = sinf(yaw) * fwd * 3.0f * dt;
        if (!blocked(px + dx, pz)) px += dx;
        if (!blocked(px, pz + dz)) pz += dz;
    }
    if (in.action || in.action_down) shoot();

    if (mode == 4 && in.confirm) for (int i = 0; i < 3; i++)
        if (!lamps[i].on && t3_dist2(px, pz, lamps[i].x, lamps[i].z) < 4.0f) {
            lamps[i].on = 1; obj_hit++;
            if (obj_hit >= 3) { exit_open = 1; c_sfx(SFX_LEVEL); }
            else { c_sfx(SFX_CONFIRM); }
            break;
        }

    for (int i = 0; i < PMAX; i++) if (picks[i].alive && t3_dist2(px, pz, picks[i].x, picks[i].z) < 1.21f) {
        picks[i].alive = false;
        health += 30; if (health > 100) health = 100;
        c_sfx(SFX_COIN);
    }

    spawn_t -= dt;
    if (spawn_t <= 0 && mode != 4) {
        if (alive_count() < (int)CAP[mode]) {
            float x, z;
            if (mode == 1) eel_pos(&x, &z);
            else if (mode == 2) {
                x = drone_x + 4.0f + (float)(core_rnd() % 30) * 0.1f;
                if (x > RW[2] - 0.7f) x = RW[2] - 0.7f;
                z = (float)(core_rnd() % 70) * 0.1f - 3.5f;
            } else edge_pos(&x, &z);
            Foe *f = spawn_foe(0, x, z, HP[mode]);
            if (f && mode == 0) f->spd = 1.35f;
            if (f && mode == 1) f->spd += 0.45f;
        }
        spawn_t = (mode == 0 && game_t > 40) ? 1.25f : GAP[mode];
    }

    int threat = 0;
    for (int i = 0; i < FMAX; i++) if (foes[i].alive) {
        Foe *f = &foes[i];
        if (mode == 4 && f->type == 9 && repel_t > 0) continue;
        float tx = mode == 0 || mode == 3 ? 0 : mode == 2 ? drone_x : px;
        float tz = mode == 0 || mode == 3 ? 0 : mode == 2 ? 0 : pz;
        float dp = t3_dist2(f->x, f->z, px, pz);
        move_to(f, tx, tz, dt, STOP[mode]);

        if (mode == 0) {
            if (t3_dist2(f->x, f->z, 0, 0) < 5.76f) {
                f->fire -= dt;
                if (f->fire <= 0) { f->fire = 1.1f; obj_hp -= 5; c_shake(1); }
            }
            if (dp < 3.24f) hurt_player(8, 3);
        } else if (mode == 1) {
            if (dp < 1.21f) hurt_player(9, 4);
        } else if (mode == 2) {
            float dd = t3_dist2(f->x, f->z, drone_x, 0);
            if (dd < 3.24f) obj_hp -= 4.0f * dt;
            if (dd < 17.64f) threat = 1;
            if (dp < 1.96f) hurt_player(7, 3);
            f->fire -= dt;
            if (f->fire <= 0 && dd < 196.0f) {
                f->fire = 2.0f + (float)(core_rnd() % 80) * 0.01f;
                int atp = core_rnd() % 4 == 0;
                orb_fire(f->x, f->z, atp ? px : drone_x, atp ? pz : 0, 3.0f,
                         atp ? 0 : 2, atp ? 7 : 6);
            }
        } else if (mode == 3) {
            f->fire -= dt;
            if (f->fire <= 0) {
                f->fire = 2.0f + (float)(core_rnd() % 90) * 0.01f;
                if (core_rnd() % 4 == 0) orb_fire(f->x, f->z, px, pz, 2.3f, 0, 9);
                else orb_fire(f->x, f->z, 0, 0, 2.1f, 1, 8);
            }
            if (dp < 1.44f) hurt_player(7, 3);
        } else if (dp < 1.21f) hurt_player(16, 6);
    }
    if (mode == 2 && !threat && drone_x < 10.4f) drone_x += 0.55f * dt;
    if (mode == 4 && !foes[0].alive) {
        Foe *f = spawn_foe(9, -9, -8, 999);
        if (f) f->spd = 1.25f;
    }

    update_orbs(dt);
    if (obj_hp < 0) obj_hp = 0;
    if (obj_hp > 100) obj_hp = 100;
    int win = mode == 0 ? game_t >= 75.0f :
              mode == 1 ? (exit_open && pz < -RD[1] + 0.8f && fabsf(px) < 2.4f) :
              mode == 2 ? drone_x >= 10.4f :
              mode == 3 ? game_t >= 70.0f :
              (exit_open && pz < -RD[4] + 1.2f && fabsf(px) < 2.4f);
    int lose = (mode == 0 || mode == 2 || mode == 3) && obj_hp <= 0;
    if (lose || (health <= 0 && !win)) {
        health = health < 0 ? 0 : health;
        over = 1; c_sfx(SFX_GAME_OVER);
    } else if (win) {
        won = 1; c_sfx(SFX_LEVEL);
    }
}

// ---------------------------------------------------------------------------
// Rendering

static void shell(void) {
    float rw = RW[mode], rd = RD[mode], h = 3.4f;
    t3_floor(pack.tex[0], 0, 0, rw * 2, rd * 2, 1.6f, FLOOR[mode]);
    t3_box(pack.tex[1], 0, 0, -rd + 0.25f, rw * 2, h, 0.5f, 1.4f, WALL[mode]);
    t3_box(pack.tex[1], 0, 0, rd - 0.25f, rw * 2, h, 0.5f, 1.4f, WALL[mode]);
    t3_box(pack.tex[1], -rw + 0.25f, 0, 0, 0.5f, h, rd * 2, 1.4f, WALL[mode]);
    t3_box(pack.tex[1], rw - 0.25f, 0, 0, 0.5f, h, rd * 2, 1.4f, WALL[mode]);
    for (int i = 0; i < WN[mode]; i++) {
        const Wall *w = &WL[mode][i];
        t3_box(pack.tex[1], w->x * 0.1f, 0, w->z * 0.1f, w->w * 0.1f, h, w->d * 0.1f, 1.2f, WALL[mode]);
    }
}

static void gate(float x, float z, bool on, Color c) {
    t3_box(pack.tex[2], x, 0, z, x ? 0.3f : 2.4f, 2.6f, x ? 2.4f : 0.3f, 1.0f,
           on ? c : P_PLUM2);
}

static void lamp_run(bool valve) {
    for (int i = 0; i < 3; i++) {
        float x = lamps[i].x, z = lamps[i].z;
        if (valve) {
            DrawCircle3D((Vector3){ x - (x < 0 ? -0.2f : 0.2f), 1.55f, z }, 0.55f,
                         (Vector3){ 0, 1, 0 }, T3_PI * 0.5f,
                         lamps[i].on ? P_MINT : P_BUTTER);
        } else {
            t3_box(pack.tex[2], x, 0, z, 0.2f, 1.8f, 0.2f, 1.0f, (Color){ 42, 38, 50, 255 });
            DrawSphere((Vector3){ x, 1.95f, z }, lamps[i].on ? 0.34f : 0.26f,
                       lamps[i].on ? P_BUTTER : (Color){ 58, 52, 68, 255 });
        }
    }
}

static void props(void) {
    Color a = AC[mode];
    if (mode == 0) {
        t3_box(pack.tex[2], 0, 0, 0, 2.7f, 0.75f, 2.7f, 1.0f, (Color){ 70, 48, 42, 255 });
        DrawCylinder((Vector3){ 0, 0.75f, 0 }, 0.75f, 1.2f, 0.45f, 8, P_PEACH);
        DrawSphere((Vector3){ sinf(anim * 2.4f) * 0.22f, 1.35f, cosf(anim * 2.4f) * 0.22f },
                   0.16f + 0.28f * obj_hp / 100.0f, a);
    } else if (mode == 1) {
        DrawCube((Vector3){ 0, 0.08f, 0 }, RW[1] * 2 - 0.5f, 0.02f, RD[1] * 2 - 0.5f,
                 (Color){ 66, 148, 175, 120 });
        lamp_run(true);
        gate(0, -RD[1] + 0.55f, exit_open, P_MINT);
    } else if (mode == 2) {
        DrawCube((Vector3){ 0, 0.06f, 0 }, RW[2] * 2 - 1, 0.04f, 0.12f, P_BUTTER);
        DrawCube((Vector3){ drone_x, 1.15f, 0 }, 0.9f, 0.55f, 0.9f, P_CREAM);
        DrawSphere((Vector3){ drone_x, 1.45f, 0 }, 0.2f, P_MINT);
        gate(RW[2] - 0.55f, 0, drone_x > 6, P_MINT);
    } else if (mode == 3) {
        Color cc = obj_hp > 50 ? P_SKY : obj_hp > 20 ? P_LAVENDER : P_ROSE;
        DrawCylinder((Vector3){ 0, 0.35f, 0 }, 0.62f, 0.0f, 1.25f, 6, cc);
        DrawCylinder((Vector3){ 0, 1.6f, 0 }, 0.0f, 0.62f, 1.25f, 6, cc);
        DrawSphere((Vector3){ 0, 1.6f, 0 }, 0.32f + sinf(anim * 2) * 0.04f,
                   (Color){ cc.r, cc.g, cc.b, 130 });
    } else {
        lamp_run(false);
        gate(0, -RD[4] + 0.55f, exit_open, P_BUTTER);
    }
}
static void draw_foe(const Foe *f) {
    float z = f->z, bob = sinf(anim * 3 + f->x + z) * 0.06f;
    Color c = mode == 0 ? P_PEACH : mode == 2 ? P_LAVENDER :
              mode == 3 ? P_SKY : (repel_t > 0 ? P_SKY : (Color){ 38, 33, 48, 255 });
    if (mode == 1) {
        DrawSphere((Vector3){ f->x, 0.55f + bob, z }, 0.32f, P_SKY);
        DrawSphere((Vector3){ f->x - 0.3f, 0.45f - bob, z - 0.2f }, 0.22f, P_MINT);
    } else if (mode == 3) {
        DrawCylinder((Vector3){ f->x, 0.15f, z }, 0.0f, 0.5f, 1.9f, 4, c);
    } else {
        float h = mode == 0 ? 1.05f : mode == 2 ? 2.0f : 2.7f;
        DrawCube((Vector3){ f->x, h * 0.5f + bob, z }, 0.58f, h, 0.58f, c);
        if (mode == 4) {
            DrawSphere((Vector3){ f->x + 0.12f, h + 0.18f + bob, z - 0.22f }, 0.065f, P_ROSE);
            DrawSphere((Vector3){ f->x - 0.12f, h + 0.18f + bob, z - 0.22f }, 0.065f, P_ROSE);
        }
    }
    if (mode == 2 && f->hp > 1)
        DrawCube((Vector3){ f->x, 2.35f, z }, 0.72f * t3_clamp(f->hp / 4.0f, 0, 1),
                 0.05f, 0.05f, P_MINT);
}
static void overlays(void) {
    Color a = AC[mode];
    c_rect(0, 0, SCREEN_W, 30, (Color){ 8, 7, 12, 232 });
    c_rect(0, 30, SCREEN_W, 2, a);
    c_text_scale(TN[mode], 6, 7, 1, P_CREAM);
    c_text_scale(CH[mode], 6, 19, 1, a);
    c_rect(140, 8, 92, 7, (Color){ 32, 26, 36, 255 });
    c_rect(140, 8, 92 * health / 100.0f, 7, health > 30 ? P_MINT : P_ROSE);
    if (mode == 0 || mode == 3) {
        float rem = mode == 0 ? (75.0f - game_t) / 75.0f : (70.0f - game_t) / 70.0f;
        c_rect(140, 18, 92 * t3_clamp(rem, 0, 1), 2, P_BUTTER);
    }

    c_text_scale(OL[mode], 278, 19, 1, a);
    if (mode == 1 || mode == 4) {
        for (int i = 0; i < 3; i++)
            c_rect(332 + i * 18, 10, 12, 8, lamps[i].on ? P_MINT : P_PLUM2);
    } else {
        c_rect(278, 8, 116, 7, (Color){ 32, 26, 36, 255 });
        c_rect(278, 8, 116 * t3_clamp(obj_hp / 100.0f, 0, 1), 7, a);
    }

    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 6, 5, 10, 245 });
        c_text_center(TN[mode], 240, 54, 36, a);
        c_text_center(CH[mode], 240, 104, 14, P_CREAM);
        c_text_center(OBJ[mode], 240, 132, 8, P_PLUM2);
        c_text_center("ENTER TO BEGIN", 240, 204, 8, P_MINT);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 6, 5, 10, 232 });
        c_rect(80, 66, 320, 132, P_CREAM);
        c_text_center(END[won ? 0 : 1][mode], 240, 82, 20, won ? P_SAGE : P_ROSE);
        c_text_center("R TO RETURN TO THE DARK", 240, 158, 8, P_PLUM2);
    }
}

void combat3d_kit_draw(void) {
    Color a = AC[mode];
    ClearBackground((Color){ (unsigned char)(a.r / 8), (unsigned char)(a.g / 8),
                              (unsigned char)(a.b / 8), 255 });
    Camera3D cam = { 0 };
    cam.position = (Vector3){ px, 1.55f, pz };
    cam.target = (Vector3){ px + cosf(yaw) * 6, 1.55f, pz + sinf(yaw) * 6 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 70;
    cam.projection = CAMERA_PERSPECTIVE;

    t3_pack_load(&pack, 0);
    BeginMode3D(cam);
    shell();
    props();
    for (int i = 0; i < FMAX; i++) if (foes[i].alive) draw_foe(&foes[i]);
    for (int i = 0; i < OMAX; i++) if (orbs[i].life > 0) {
        Color c = orbs[i].tgt == 1 ? P_SKY : orbs[i].tgt == 2 ? P_BUTTER : P_ROSE;
        DrawSphere((Vector3){ orbs[i].x, orbs[i].y, orbs[i].z }, 0.18f, c);
    }
    for (int i = 0; i < PMAX; i++) if (picks[i].alive) {
        float y = 0.5f + sinf(anim * 3 + i) * 0.12f;
        Color c = picks[i].type == 0 ? P_MINT : P_BUTTER;
        DrawCube((Vector3){ picks[i].x, y, picks[i].z }, 0.42f, 0.42f, 0.42f, c);
    }
    EndMode3D();

    t3_crosshair(a);
    overlays();
}

const char *combat3d_kit_hud(void) {
    if (mode == 1 || mode == 4)
        return TextFormat("%s  %s  HP %d  %s %d/3", TN[mode], CH[mode], (int)health, OL[mode], obj_hit);
    return TextFormat("%s  %s  HP %d  %s %d", TN[mode], CH[mode], (int)health, OL[mode], (int)obj_hp);
}
