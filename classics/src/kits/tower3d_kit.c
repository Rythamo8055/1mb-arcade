#include "tower3d_kit.h"
#include "threed.h"
#include <string.h>

/* One shared 3D strategy kit, five self-contained modes. */
#define T3_MAXD 10
#define T3_MAXB 16
#define T3_MAXC 6

static T3Pack pack;
static int mode, phase, over, won;
static float intro_t, anim, time_left;
static int score;

static Camera3D cam3(float x, float y, float z, float tx, float ty, float tz, float fovy) {
    Camera3D c = { 0 };
    c.position = (Vector3){ x, y, z };
    c.target = (Vector3){ tx, ty, tz };
    c.up = (Vector3){ 0, 1, 0 };
    c.fovy = fovy;
    c.projection = CAMERA_PERSPECTIVE;
    return c;
}


static Color typcol(int t) { return t == 0 ? P_BUTTER : t == 1 ? P_SKY : P_MINT; }

static void tbox(float x, float y, float z, float w, float h, float d, Color c) {
    t3_box(pack.tex[1], x, y, z, w, h, d, 1.25f, c);
}

static void tfloor(float x, float z, float w, float d) {
    t3_floor(pack.tex[0], x, z, w, d, 2.0f, WHITE);
}

/* Textured 3D arena used by four modes. */
static void room(float ex, float ez) {
    tfloor(0, 0, ex * 2, ez * 2);
    tbox(0, 0, -ez, ex * 2, 1.4f, 0.4f, WHITE);
}

static void topbar(const char *a, const char *b, float frac, Color c) {
    c_rect(0, 0, SCREEN_W, 25, (Color){ 18, 14, 26, 224 });
    c_text_scale(a, 6, 7, 1, P_CREAM);
    c_text_scale(b, SCREEN_W - 6 - c_text_width(b, 1), 7, 1, P_BUTTER);
    if (frac >= 0) c_bar(6, 19, SCREEN_W - 12, 3, frac, c, (Color){ 48, 40, 54, 255 });
}

static const char *mname[5] = { "ANTENNA", "SWARM GARDEN", "BRIDGE BUILDER", "SIGNAL TOWER", "FOUNDRY" };
static const char *mopen[5] = {
    "Hold the mast against five drone waves.",
    "Plant three turrets, then guard the tree.",
    "Six blocks. One gap. Reach the gate.",
    "Turn three relays to light three receivers.",
    "Sort six crates into matching chutes."
};
static const char *mwin[5] = { "MAST HELD", "GARDEN HELD", "CROSSING MADE", "TOWER OPEN", "SHIFT COMPLETE" };
static const char *mlose[5] = { "MAST DOWN", "TREE FELLED", "STILL STRANDED", "BEAM LOST", "SHIFT FAILED" };

static void draw_intro(void) {
    if (intro_t <= 0) return;
    c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 6, 12, 242 });
    c_rect(92, 48, 296, 174, (Color){ 22, 18, 30, 255 });
    c_text_center(mname[mode], SCREEN_W * 0.5f, 66, 24, P_CREAM);
    c_text_center(mopen[mode], SCREEN_W * 0.5f, 108, 8, P_LAVENDER);
    c_text_center("ARROWS   SPACE / ENTER BEGIN   R RESTART", SCREEN_W * 0.5f, 158, 8, P_BUTTER);
}

static void draw_end(void) {
    if (!over && !won) return;
    c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 6, 12, 220 });
    c_rect(90, 74, 300, 122, P_CREAM);
    c_text_center(won ? mwin[mode] : mlose[mode], SCREEN_W * 0.5f, 92, 20, won ? P_SAGE : P_ROSE);
    c_text_center(TextFormat("SCORE %d", score), SCREEN_W * 0.5f, 130, 8, P_PLUM);
    c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 172, 8, P_PLUM2);
}


/* ---------------- 0 ANTENNA ---------------- */
typedef struct { float x, z, y, s; int hp; bool alive; } Drone;
static Drone drones[T3_MAXD];
static float a_aimx, a_aimz, a_cd, a_hp;
static float a_tx0, a_tz0, a_tx1, a_tz1, a_tt, a_inter;
static int a_wave;

static void a_spawn(int w) {
    a_wave = w;
    for (int i = 0; i < T3_MAXD; i++) drones[i].alive = false;
    int n = 3 + w; if (n > T3_MAXD) n = T3_MAXD;
    for (int i = 0; i < n; i++) {
        float an = (float)(core_rnd() % 1000) * 0.006283f;
        float rad = 8.8f + (float)(core_rnd() % 30) * 0.1f;
        drones[i].x = cosf(an) * rad;
        drones[i].z = sinf(an) * rad;
        drones[i].y = 0.9f + (float)(core_rnd() % 100) * 0.02f;
        drones[i].s = 0.55f + 0.09f * w + (float)(i % 3) * 0.05f;
        drones[i].hp = (w >= 3 && i % 4 == 3) ? 2 : 1;
        drones[i].alive = true;
    }
    c_sfx(SFX_START);
}

static void a_fire(void) {
    a_cd = 0.22f;
    int best = -1; float bd = 2.4f;
    for (int i = 0; i < T3_MAXD; i++) if (drones[i].alive) {
        float d = t3_dist2(drones[i].x, drones[i].z, a_aimx, a_aimz);
        if (d < bd) { bd = d; best = i; }
    }
    a_tx0 = 0; a_tz0 = 5.4f; a_tx1 = a_aimx; a_tz1 = a_aimz; a_tt = 0.12f;
    if (best >= 0) {
        c_sfx(SFX_HIT);
        if (--drones[best].hp <= 0) {
            drones[best].alive = false;
            score += 50;
            c_sfx(SFX_SCORE);
        }
    } else c_sfx(SFX_TICK);
}

static void a_update(Input in, float dt) {
    if (a_tt > 0) a_tt -= dt;
    if (a_cd > 0) a_cd -= dt;
    if (phase == 1) {
        float sp = 5.0f * dt;
        a_aimx += (float)((in.right ? 1 : 0) - (in.left ? 1 : 0)) * sp;
        a_aimz += (float)((in.down ? 1 : 0) - (in.up ? 1 : 0)) * sp;
        float d2 = a_aimx * a_aimx + a_aimz * a_aimz;
        if (d2 > 42.25f) {
            float k = 6.5f / sqrtf(d2);
            a_aimx *= k; a_aimz *= k;
        }
        if ((in.action || in.action_down) && a_cd <= 0) a_fire();
        int alive = 0;
        for (int i = 0; i < T3_MAXD; i++) if (drones[i].alive) {
            Drone *d = &drones[i];
            float dx = -d->x, dz = -d->z;
            float len = sqrtf(dx * dx + dz * dz) + 0.001f;
            if (len < 1.7f) {
                d->alive = false;
                a_hp -= 12;
                c_shake(3);
                c_sfx(SFX_HIT);
            } else {
                d->x += dx / len * d->s * dt;
                d->z += dz / len * d->s * dt;
            }
            if (d->alive) alive++;
        }
        if (a_hp <= 0) {
            a_hp = 0;
            over = 1;
            c_sfx(SFX_GAME_OVER);
            return;
        }
        if (alive == 0) {
            if (a_wave >= 5) {
                won = 1;
                score += 1000;
                c_sfx(SFX_LEVEL);
            } else {
                phase = 2;
                a_inter = 2.0f;
                c_sfx(SFX_CONFIRM);
            }
        }
    } else if (phase == 2) {
        a_inter -= dt;
        if (a_inter <= 0) { phase = 1; a_spawn(a_wave + 1); }
    }
}

static void ant_init(void) {
    memset(drones, 0, sizeof drones);
    a_aimx = 0; a_aimz = -4;
    a_cd = 0; a_hp = 100; a_tt = 0; a_inter = 0;
    a_wave = 0;
    score = 0;
    phase = 1;
    a_spawn(1);
}

static void draw_antenna(void) {
    Camera3D cam = cam3(0, 10.0f, 13.0f, 0, 1.6f, 0, 58);
    BeginMode3D(cam);
    room(12, 12);
    tbox(0, 0, 0, 3.0f, 0.35f, 3.0f, WHITE);
    tbox(0, 0.35f, 0, 1.5f, 4.4f, 1.5f, WHITE);
    for (int i = 0; i < T3_MAXD; i++) if (drones[i].alive) {
        Drone *d = &drones[i];
        DrawCube((Vector3){ d->x, d->y, d->z }, d->s, d->s, d->s,
                 d->hp > 1 ? P_ROSE : P_PEACH);
    }
    DrawCircle3D((Vector3){ a_aimx, 0.12f, a_aimz }, 1.05f, (Vector3){ 1, 0, 0 }, 90, P_BUTTER);
    if (a_tt > 0) DrawLine3D((Vector3){ a_tx0, 1.4f, a_tz0 }, (Vector3){ a_tx1, 1.4f, a_tz1 }, P_CREAM);
    EndMode3D();
    topbar("ANTENNA",
           TextFormat("HP %d   WAVE %d/5   SCORE %d", (int)a_hp, a_wave, score),
           a_hp / 100.0f, a_hp > 35 ? P_MINT : P_ROSE);
}

/* ---------------- 1 SWARM GARDEN ---------------- */
typedef struct { float x, z; bool used; } GPlot;
typedef struct { float x, z, hp, s; int type; bool alive; } Bug;
static const float gpos[3][2] = { { -4, -1 }, { 0, -3 }, { 4, -1 } };
static GPlot gplot[3];
static Bug gbug[T3_MAXB];
static int gsel, gnt, g_tree;
static float g_spawn, g_cd[3], g_fl[3];

static void g_init(void) {
    memset(gplot, 0, sizeof gplot);
    memset(gbug, 0, sizeof gbug);
    gsel = 0; gnt = 0; g_tree = 36; g_spawn = 1.0f;
    for (int i = 0; i < 3; i++) { g_cd[i] = 0; g_fl[i] = 0; }
    score = 0;
    phase = 0;
    time_left = 0;
}

static void g_spawn_bug(void) {
    for (int i = 0; i < T3_MAXB; i++) if (!gbug[i].alive) {
        Bug *b = &gbug[i];
        float a = (float)(core_rnd() % 2000) * 0.0031416f;
        b->x = cosf(a) * 10.5f;
        b->z = sinf(a) * 10.5f;
        b->hp = 2 + (int)(core_rnd() % 2);
        b->s = 0.55f + (float)(core_rnd() % 30) * 0.01f;
        b->type = (int)(core_rnd() % 3);
        b->alive = true;
        return;
    }
}

static void g_update(Input in, float dt) {
    if (phase == 0) {
        if (in.left_pressed || in.up_pressed) gsel = (gsel + 2) % 3;
        if (in.right_pressed || in.down_pressed) gsel = (gsel + 1) % 3;
        if (in.confirm || in.action) {
            if (gplot[gsel].used) c_sfx(SFX_ERROR);
            else {
                gplot[gsel].used = true;
                gnt++;
                g_cd[gsel] = 0.2f;
                c_sfx(SFX_CONFIRM);
                if (gnt == 3) {
                    phase = 1;
                    time_left = 70;
                    g_spawn = 0.7f;
                    c_sfx(SFX_START);
                }
            }
        }
        return;
    }

    time_left -= dt;
    g_spawn -= dt;
    if (g_spawn <= 0) {
        g_spawn_bug();
        g_spawn = 1.9f - (70 - time_left) * 0.012f;
        if (g_spawn < 0.8f) g_spawn = 0.8f;
    }
    for (int i = 0; i < T3_MAXB; i++) if (gbug[i].alive) {
        Bug *b = &gbug[i];
        float dx = -b->x, dz = 4.5f - b->z;
        float d = sqrtf(dx * dx + dz * dz) + 0.001f;
        if (d < 1.3f) {
            b->alive = false;
            g_tree -= 2;
            c_shake(3);
            c_sfx(SFX_HIT);
        } else {
            b->x += dx / d * b->s * dt;
            b->z += dz / d * b->s * dt;
        }
    }
    for (int i = 0; i < 3; i++) if (gplot[i].used) {
        if (g_fl[i] > 0) g_fl[i] -= dt;
        if (g_cd[i] > 0) { g_cd[i] -= dt; continue; }
        int best = -1; float bd = 49.0f;
        for (int j = 0; j < T3_MAXB; j++) if (gbug[j].alive) {
            float d = t3_dist2(gbug[j].x, gbug[j].z, gpos[i][0], gpos[i][1]);
            if (d < bd) { bd = d; best = j; }
        }
        if (best >= 0) {
            g_cd[i] = 0.5f;
            g_fl[i] = 0.13f;
            c_sfx(SFX_TICK);
            if (--gbug[best].hp <= 0) {
                gbug[best].alive = false;
                score += 25;
                c_sfx(SFX_SCORE);
            }
        }
    }
    if (g_tree <= 0) {
        g_tree = 0;
        over = 1;
        c_sfx(SFX_GAME_OVER);
        return;
    }
    if (time_left <= 0) {
        time_left = 0;
        won = 1;
        phase = 2;
        score += 700;
        c_sfx(SFX_LEVEL);
    }
}

static void draw_garden(void) {
    Camera3D cam = cam3(0, 11.5f, 13.0f, 0, 1.2f, 0, 60);
    BeginMode3D(cam);
    room(11, 11);
    tbox(0, 0, 4.5f, 1.5f, 1.6f, 1.5f, (Color){ 196, 164, 124, 255 });
    tbox(0, 1.6f, 4.5f, 3.4f, 1.7f, 3.4f, (Color){ 190, 230, 190, 255 });
    for (int i = 0; i < 3; i++) {
        if (!gplot[i].used) {
            tbox(gpos[i][0], 0, gpos[i][1], 2.3f, 0.16f, 2.3f,
                 (phase == 0 && i == gsel) ? P_BUTTER : WHITE);
        } else {
            tbox(gpos[i][0], 0, gpos[i][1], 1.3f, 1.4f, 1.3f, g_fl[i] > 0 ? P_BUTTER : WHITE);
        }
    }
    for (int i = 0; i < T3_MAXB; i++) if (gbug[i].alive) {
        Bug *b = &gbug[i];
        DrawCube((Vector3){ b->x, 0.5f, b->z }, 0.56f, 0.56f, 0.56f, typcol(b->type));
    }
    EndMode3D();
    topbar("SWARM GARDEN",
           phase == 0 ? TextFormat("TURRETS %d/3   PLOT %d", gnt, gsel + 1)
                      : TextFormat("TREE %d   TURRETS %d   %02ds", g_tree, gnt, (int)time_left),
           phase == 0 ? gnt / 3.0f : g_tree / 36.0f, g_tree > 10 ? P_MINT : P_ROSE);
    if (phase == 0) c_text_center("ARROWS PLOT   ENTER PLANT", SCREEN_W * 0.5f, 238, 8, P_CREAM);
}

/* ---------------- 2 BRIDGE BUILDER ---------------- */
static float b_px, b_pz;
static int b_built, b_blocks;

static bool b_support(float x, float z) {
    if (fabsf(x) > 3.7f || z > 12.6f || z < -12.6f) return false;
    if (z > 5.7f || z < -5.7f) return true;
    if (fabsf(x) > 1.5f) return false;
    for (int i = 0; i < b_built; i++) {
        float bz = 5.0f - (float)i * 2.0f;
        if (fabsf(z - bz) < 1.06f) return true;
    }
    return false;
}

static void b_init(void) {
    b_px = 0; b_pz = 8.5f;
    b_built = 0; b_blocks = 6;
    score = 0;
    phase = 1;
}

static void b_update(Input in, float dt) {
    float mv = 4.0f * dt;
    float nx = b_px + (float)((in.right ? 1 : 0) - (in.left ? 1 : 0)) * mv;
    float nz = b_pz + (float)((in.down ? 1 : 0) - (in.up ? 1 : 0)) * mv;
    if (b_support(nx, b_pz)) b_px = nx;
    if (b_support(b_px, nz)) b_pz = nz;
    if ((in.action || in.confirm) && b_built < 6 && b_blocks > 0) {
        b_built++;
        b_blocks--;
        score += 100;
        c_sfx(SFX_CONFIRM);
    }
    if (b_built == 6 && b_pz < -5.9f) {
        won = 1;
        phase = 2;
        score += 500;
        c_sfx(SFX_LEVEL);
    }
}

static void draw_bridge(void) {
    Camera3D cam = cam3(b_px * 0.35f, 5.4f, b_pz + 7.5f,
                        b_px * 0.35f, 0.6f, b_pz - 4.0f, 62);
    BeginMode3D(cam);
    DrawCube((Vector3){ 0, -5, 0 }, 10, 8, 14, (Color){ 18, 16, 24, 255 });
    tfloor(0, 9, 8, 8);
    tfloor(0, -9, 8, 8);
    for (int i = 0; i < b_built; i++)
        tbox(0, 0.08f, 5.0f - (float)i * 2.0f, 3.0f, 0.35f, 2.0f, WHITE);
    tbox(0, 0, -10.6f, 5.0f, 3.2f, 0.6f, WHITE);
    DrawCapsule((Vector3){ b_px, 0.6f, b_pz }, (Vector3){ b_px, 1.2f, b_pz }, 0.28f, 6, 8, P_PEACH);
    EndMode3D();
    topbar("BRIDGE BUILDER",
           TextFormat("BLOCKS %d/6   LEFT %d   SCORE %d", b_built, b_blocks, score),
           b_built / 6.0f, P_BUTTER);
    if (b_built < 6) c_text_center("WALK TO EDGE   SPACE PLACES BLOCK", SCREEN_W * 0.5f, 238, 8, P_CREAM);
    else c_text_center("CROSS TO THE GATE", SCREEN_W * 0.5f, 238, 8, P_MINT);
}

/* ---------------- 3 SIGNAL TOWER ---------------- */
static const float sig_relay[3][2] = { { 0, 4 }, { 0, -4 }, { 4, -4 } };
static const float sig_recv[3][2] = { { -4, 4 }, { 0, 0 }, { 4, 0 } };
static const float sig_exit[2] = { 6.5f, 7.0f };
static int sig_sel, sig_rot[3], sig_hits, sig_mask, sig_n;
static float sig_beam[24][2], sig_px, sig_pz;

static float sgw(int g) { return (float)(g - 4) * 2.0f; }

static void sig_compute(void) {
    int x = 0, y = 6, d = 0, seen = 0;
    sig_n = 0;
    sig_beam[sig_n][0] = sgw(x); sig_beam[sig_n][1] = sgw(y); sig_n++;
    for (int st = 0; st < 32; st++) {
        x += (d == 0) - (d == 2);
        y += (d == 1) - (d == 3);
        if (x < 0 || x > 8 || y < 0 || y > 8) break;
        if (sig_n < 24) {
            sig_beam[sig_n][0] = sgw(x);
            sig_beam[sig_n][1] = sgw(y);
            sig_n++;
        }
        if (x == 2 && y == 6) seen |= 1;
        if (x == 4 && y == 4) seen |= 2;
        if (x == 6 && y == 4) seen |= 4;
        int r = -1;
        if (x == 4 && y == 6) r = 0;
        else if (x == 4 && y == 2) r = 1;
        else if (x == 6 && y == 2) r = 2;
        if (r >= 0) {
            static const int slash[4] = { 3, 2, 1, 0 };
            static const int back[4] = { 1, 0, 3, 2 };
            d = sig_rot[r] ? back[d] : slash[d];
        }
    }
    sig_mask = seen;
    sig_hits = (seen & 1) + ((seen & 2) >> 1) + ((seen & 4) >> 2);
}

static void s_init(void) {
    sig_sel = 0;
    sig_rot[0] = 1; sig_rot[1] = 1; sig_rot[2] = 0;
    sig_px = -7; sig_pz = -7;
    sig_hits = 0; sig_mask = 0;
    score = 0;
    phase = 1;
    sig_compute();
}

static void s_update(Input in, float dt) {
    if (phase == 1) {
        if (in.up_pressed) sig_sel = (sig_sel + 2) % 3;
        if (in.down_pressed) sig_sel = (sig_sel + 1) % 3;
        if (in.left_pressed || in.right_pressed) sig_rot[sig_sel] ^= 1;
        sig_compute();
        if (sig_hits == 3) {
            phase = 2;
            score += 600;
            c_sfx(SFX_LEVEL);
        }
    } else {
        float mv = 4.2f * dt;
        sig_px += (float)((in.right ? 1 : 0) - (in.left ? 1 : 0)) * mv;
        sig_pz += (float)((in.down ? 1 : 0) - (in.up ? 1 : 0)) * mv;
        sig_px = t3_clamp(sig_px, -8.2f, 8.2f);
        sig_pz = t3_clamp(sig_pz, -8.2f, 8.2f);
        if (t3_dist2(sig_px, sig_pz, sig_exit[0], sig_exit[1]) < 0.81f) {
            won = 1;
            score += 500;
            c_sfx(SFX_LEVEL);
        }
    }
}

static void draw_signal(void) {
    Camera3D cam = phase == 1
        ? cam3(0, 15, 11, 0, 0.8f, 0, 60)
        : cam3(sig_px * 0.45f, 8.5f, sig_pz + 7.5f, sig_px * 0.45f, 0.7f, sig_pz - 2, 62);
    BeginMode3D(cam);
    room(9, 9);
    tbox(-8, 0, 4, 1.2f, 1.9f, 1.2f, WHITE);
    for (int i = 0; i < 3; i++) {
        float x = sig_relay[i][0], z = sig_relay[i][1];
        tbox(x, 0, z, 1.3f, 1.1f, 1.3f, (phase == 1 && i == sig_sel) ? P_CREAM : WHITE);
        float a = sig_rot[i] ? 1.0f : -1.0f;
        DrawLine3D((Vector3){ x - 0.5f, 1.16f, z - 0.5f * a },
                   (Vector3){ x + 0.5f, 1.16f, z + 0.5f * a }, P_BUTTER);
    }
    for (int i = 0; i < 3; i++) {
        bool lit = (sig_mask >> i) & 1;
        DrawCube((Vector3){ sig_recv[i][0], lit ? 0.85f : 0.6f, sig_recv[i][1] },
                 0.9f, lit ? 1.7f : 1.2f, 0.9f, lit ? P_MINT : (Color){ 120, 112, 132, 255 });
    }
    for (int i = 0; i < sig_n - 1; i++)
        DrawLine3D((Vector3){ sig_beam[i][0], 1.8f, sig_beam[i][1] },
                   (Vector3){ sig_beam[i + 1][0], 1.8f, sig_beam[i + 1][1] }, P_BUTTER);
    tbox(sig_exit[0], 0, sig_exit[1], 2.6f, 2.4f, 0.4f, WHITE);
    if (phase == 2) DrawCapsule((Vector3){ sig_px, 0.55f, sig_pz },
                                (Vector3){ sig_px, 1.15f, sig_pz }, 0.28f, 6, 8, P_PEACH);
    EndMode3D();
    topbar("SIGNAL TOWER",
           phase == 1 ? TextFormat("BEAM %d/3   RELAY %d %s", sig_hits, sig_sel + 1,
                                   sig_rot[sig_sel] ? "BACK" : "SLASH")
                      : TextFormat("BEAM %d/3   EXIT OPEN   SCORE %d", sig_hits, score),
           sig_hits / 3.0f, P_SKY);
}

/* ---------------- 4 FOUNDRY ---------------- */
typedef struct { float x; int type; bool active; } Crate;
static Crate fcrate[T3_MAXC];
static int fsel, f_done, f_lost;
static float jam_t, jam_next;

static void f_init(void) {
    for (int i = 0; i < T3_MAXC; i++) {
        fcrate[i].x = -4.5f - (float)i * 2.2f;
        fcrate[i].type = i % 3;
        fcrate[i].active = true;
    }
    fsel = 0; f_done = 0; f_lost = 0;
    jam_t = 0; jam_next = 7.0f;
    time_left = 70;
    score = 0;
    phase = 1;
}

static void f_update(Input in, float dt) {
    if (time_left > 0) time_left -= dt;
    if (jam_t > 0) jam_t -= dt;
    jam_next -= dt;
    if (jam_next <= 0 && jam_t <= 0) {
        jam_t = 1.7f;
        jam_next = 8.0f + (float)(core_rnd() % 400) * 0.01f;
        c_sfx(SFX_ERROR);
    }
    if (in.up_pressed || in.left_pressed) fsel = (fsel + 2) % 3;
    if (in.down_pressed || in.right_pressed) fsel = (fsel + 1) % 3;
    float sp = (jam_t > 0 ? 1.4f : 1.0f) * dt;
    for (int i = 0; i < T3_MAXC; i++) if (fcrate[i].active) {
        fcrate[i].x += sp;
        if (fcrate[i].x > 9.4f) {
            fcrate[i].active = false;
            f_lost++;
            c_sfx(SFX_ERROR);
        }
    }
    if (in.action) {
        if (jam_t > 0) c_sfx(SFX_ERROR);
        else {
            int best = -1; float bx = 0;
            for (int i = 0; i < T3_MAXC; i++) if (fcrate[i].active &&
                fcrate[i].x > 2.0f && fcrate[i].x < 8.8f && fcrate[i].x > bx) {
                bx = fcrate[i].x; best = i;
            }
            if (best < 0) c_sfx(SFX_ERROR);
            else {
                Crate *c = &fcrate[best];
                c->active = false;
                if (c->type == fsel) {
                    f_done++;
                    score += 100;
                    c_sfx(SFX_SCORE);
                } else {
                    f_lost++;
                    c_sfx(SFX_ERROR);
                }
            }
        }
    }
    if (f_done >= 6) {
        won = 1;
        phase = 2;
        score += 800;
        c_sfx(SFX_LEVEL);
    } else if (f_done + f_lost >= 6 || time_left <= 0) {
        if (time_left < 0) time_left = 0;
        over = 1;
        c_sfx(SFX_GAME_OVER);
    }
}

static void draw_foundry(void) {
    Camera3D cam = cam3(-1, 9, 13, 0, 0.8f, 0, 60);
    BeginMode3D(cam);
    room(16, 10);
    t3_box(pack.tex[2], -4, 0.3f, 0, 24, 0.7f, 2.6f, 1.4f, WHITE);
    tbox(-4, 0.2f, -1.5f, 24, 0.55f, 0.2f, (Color){ 220, 210, 220, 255 });
    tbox(-4, 0.2f, 1.5f, 24, 0.55f, 0.2f, (Color){ 220, 210, 220, 255 });
    DrawCube((Vector3){ 5.0f, 1.02f, 0 }, 1.2f, 0.05f, 2.4f, P_BUTTER);
    for (int i = 0; i < T3_MAXC; i++) if (fcrate[i].active)
        DrawCube((Vector3){ fcrate[i].x, 1.25f, 0 }, 0.95f, 0.95f, 0.95f, typcol(fcrate[i].type));
    for (int i = 0; i < 3; i++) {
        float z = (float)(i - 1) * 3.0f;
        tbox(9.5f, 0, z, 2.2f, 0.5f, 2.5f, typcol(i));
        if (i == fsel) DrawCube((Vector3){ 9.5f, 1.35f, z }, 0.24f, 1.5f, 0.24f, P_CREAM);
    }
    if (jam_t > 0) {
        float jx = 2.0f + sinf(anim * 5) * 2.5f;
        DrawCube((Vector3){ jx, 3.0f, 0.8f }, 0.65f, 0.65f, 0.65f, P_ROSE);
        DrawLine3D((Vector3){ jx, 2.7f, 0.8f }, (Vector3){ jx, 1.1f, 0 }, P_BUTTER);
    }
    EndMode3D();
    topbar("FOUNDRY",
           TextFormat("SORTED %d/6   LOST %d   %02ds   CHUTE %d", f_done, f_lost,
                      (int)time_left, fsel + 1),
           f_done / 6.0f, f_done < 6 ? P_BUTTER : P_MINT);
    if (jam_t > 0) {
        c_rect(200, 32, 80, 20, (Color){ 96, 26, 42, 220 });
        c_text_center("JAMMED", 240, 38, 8, P_CREAM);
    }
}

/* ---------------- public API ---------------- */
void tower3d_kit_init(int m) {
    mode = (m < 0 || m > 4) ? 0 : m;
    over = 0;
    won = 0;
    intro_t = 3.0f;
    anim = 0;
    time_left = 0;
    score = 0;
    phase = 0;
    switch (mode) {
        case 0: ant_init(); break;
        case 1: g_init(); break;
        case 2: b_init(); break;
        case 3: s_init(); break;
        default: f_init(); break;
    }
}

void tower3d_kit_update(Input in, float dt) {
    if (in.restart) { tower3d_kit_init(mode); return; }
    if (over || won) {
        if (in.action || in.confirm) tower3d_kit_init(mode);
        return;
    }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.action || in.confirm) intro_t = 0;
        return;
    }
    anim += dt;
    switch (mode) {
        case 0: a_update(in, dt); break;
        case 1: g_update(in, dt); break;
        case 2: b_update(in, dt); break;
        case 3: s_update(in, dt); break;
        default: f_update(in, dt); break;
    }
}

void tower3d_kit_draw(void) {
    t3_pack_load(&pack, 0);
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H,
                           (Color){ 16, 14, 22, 255 }, (Color){ 40, 36, 48, 255 });
    switch (mode) {
        case 0: draw_antenna(); break;
        case 1: draw_garden(); break;
        case 2: draw_bridge(); break;
        case 3: draw_signal(); break;
        default: draw_foundry(); break;
    }
    draw_intro();
    draw_end();
}

const char *tower3d_kit_hud(void) {
    switch (mode) {
        case 0: return TextFormat("ANTENNA  HP %d  WAVE %d/5", (int)a_hp, a_wave);
        case 1: return phase == 0 ? TextFormat("SWARM GARDEN  TURRETS %d/3", gnt)
                                  : TextFormat("SWARM GARDEN  TREE %d  %ds", g_tree, (int)time_left);
        case 2: return TextFormat("BRIDGE BUILDER  BLOCKS %d/6  LEFT %d", b_built, b_blocks);
        case 3: return TextFormat("SIGNAL TOWER  BEAM %d/3", sig_hits);
        default: return TextFormat("FOUNDRY  SORTED %d/6  LOST %d  %ds", f_done, f_lost, (int)time_left);
    }
}
