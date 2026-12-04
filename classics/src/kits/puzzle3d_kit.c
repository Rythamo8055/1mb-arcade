#include "puzzle3d_kit.h"
#include "threed.h"
#include <string.h>

#define NH 3.4f

typedef struct { float x, z, w, d, h; } Wall;

static T3Pack pack;
static Wall wall[8];
static int nwall, mode, over, won, progress;
static float room_w, room_d, px, pz, yaw, pscale, health, oxygen;
static float intro_t, msg_t, hurt_t, anim, sent_x, sent_z, sent_a;
static const char *msg;

static const char *gname[5] = { "ROOM 404", "SALT MACHINE", "LIGHTWELL", "DEEP ARCHIVE", "TINY GIANT" };
static const char *gchar[5] = { "JUNO VALE", "BRINE", "MIRA", "ARCHIVIST WICK", "PIP" };
static const char *gintro[5] = {
    "Wake three plates in order. Avoid the sentry.",
    "Read the order. Turn three valves. Do not wake the sea.",
    "Turn three mirrors until every receiver blooms.",
    "Scan four glyphs before the sentry drinks the air.",
    "Grow for high keys. Shrink for the low door."
};
static const char *gend[5] = {
    "Room 404 opens one last door.",
    "The tank brims. Brine walks out dry.",
    "The well blooms. Mira climbs home.",
    "The archive remembers, and lets Wick go.",
    "Three keys, the right size, one door."
};

// --- mode data -------------------------------------------------------------
static float plate_x[3] = { -7, 7, 0 }, plate_z[3] = { 3, 3, -4 };
static int plate_hit[3];
static float valve_x[3] = { -8, 8, -8 }, valve_z[3] = { 5, 0, -7 };
static int valve_order[3], valve_step;
static float mir_x[3] = { -6, 6, 0 }, mir_z[3] = { 0, 0, 6 };
static int mir_ang[3], mir_tgt[3], mir_lit[3];
static float rec_x[3] = { -8.2f, 8.2f, 0 }, rec_z[3] = { -4, -4, -8.2f };
static float glyph_x[4] = { -8, 8, -8, 8 }, glyph_z[4] = { -6, -6, 2, 8 };
static int glyph_got[4];
static float key_x[3] = { 0, -7, 7 }, key_z[3] = { -6, 5, 5 };
static int key_got[3];
static float pad_x[2] = { -4, 4 }, pad_z[2] = { 7, 7 };

static void say(const char *s, float t) { msg = s; msg_t = t; }
static bool near(float x, float z, float r) { return t3_dist2(px, pz, x, z) < r * r; }

static const Wall layout[5][5] = {
    { { -3.2f, -3, 0.5f, 8, NH }, { 3.2f, -3, 0.5f, 8, NH } },
    { { -5, 5, 0.6f, 4, NH }, { 5, 0, 0.6f, 4, NH }, { -5, -6, 0.6f, 4, NH }, { 0, 8.5f, 7, 0.5f, NH } },
    { { -5.5f, -5.5f, 0.9f, 0.9f, NH }, { 5.5f, 5.5f, 0.9f, 0.9f, NH } },
    { { -3, -3, 12, 1.1f, NH }, { 3, 3, 12, 1.1f, NH } },
    { { -6, 0, 8, 0.5f, NH }, { 6, 0, 8, 0.5f, NH }, { 0, 0, 4, 0.5f, 1.35f },
      { -7, 4.5f, 2.5f, 2.5f, 2.5f }, { 7, 4.5f, 2.5f, 2.5f, 2.5f } }
};
static const int wcount[5] = { 2, 4, 2, 2, 5 };
static const float room_hd[5] = { 11, 12, 9, 11, 11 };
static const float spawn_z[5] = { 7.5f, 10.5f, -6.5f, 8.5f, 8.5f };

static void arrange404(void) {
    wall[0] = (Wall){ -3.2f + progress * 0.55f, -3.0f + progress * 0.9f, 0.5f, 8.0f, NH };
    wall[1] = (Wall){ 3.2f - progress * 0.45f, -3.0f - progress * 0.6f, 0.5f, 8.0f, NH };
}

static void setup_walls(void) {
    room_w = mode == 2 ? 9 : 10; room_d = room_hd[mode];
    nwall = wcount[mode];
    for (int i = 0; i < nwall; i++) wall[i] = layout[mode][i];
    if (mode == 0) arrange404();
}

static bool blocked(float x, float z) {
    if (x < -room_w + 0.45f || x > room_w - 0.45f ||
        z < -room_d + 0.45f || z > room_d - 0.45f) return true;
    for (int i = 0; i < nwall; i++) {
        Wall *w = &wall[i];
        if (fabsf(x - w->x) < w->w * 0.5f + 0.32f &&
            fabsf(z - w->z) < w->d * 0.5f + 0.32f) {
            if (w->h < 2.0f && pscale <= 0.8f) continue; // crawl under the low door
            return true;
        }
    }
    return false;
}

static void setup(void) {
    memset(plate_hit, 0, sizeof plate_hit);
    memset(mir_lit, 0, sizeof mir_lit);
    memset(glyph_got, 0, sizeof glyph_got);
    memset(key_got, 0, sizeof key_got);
    valve_step = 0;
    progress = 0;
    over = won = 0;
    pscale = 1.0f;
    health = 100;
    oxygen = 100;
    intro_t = 3.2f;
    msg_t = hurt_t = anim = 0;
    msg = "";
    sent_a = 4.2f;
    sent_x = -2.5f; sent_z = -5;
    px = 0; pz = spawn_z[mode]; yaw = mode == 2 ? 1.5708f : -1.5708f;
    for (int i = 0; i < 3; i++) valve_order[i] = i;
    for (int i = 2; i > 0; i--) {
        int j = (int)(core_rnd() % (unsigned)(i + 1));
        int t = valve_order[i]; valve_order[i] = valve_order[j]; valve_order[j] = t;
    }
    for (int i = 0; i < 3; i++) {
        mir_tgt[i] = (int)(core_rnd() & 3u);
        mir_ang[i] = (mir_tgt[i] + 1 + (int)(core_rnd() & 1u)) & 3;
    }
    setup_walls();
}

void puzzle3d_kit_init(int m) { mode = m < 0 || m > 4 ? 0 : m; setup(); }

// --- update ----------------------------------------------------------------
static void hit(int dmg, float kx, float kz) {
    if (hurt_t > 0) return;
    health -= dmg;
    hurt_t = 1.0f;
    px += (px - kx) * 0.35f;
    pz += (pz - kz) * 0.35f;
    c_shake(5); c_sfx(SFX_HIT);
    if (health <= 0) { health = 0; over = 1; c_sfx(SFX_GAME_OVER); }
}

static void do_mode(Input in, float dt) {
    if (mode == 0) {
        if (in.confirm || in.action) {
            int p = -1;
            for (int i = 0; i < 3; i++)
                if (!plate_hit[i] && near(plate_x[i], plate_z[i], 1.35f)) { p = i; break; }
            if (p >= 0) {
                if (p == progress) {
                    plate_hit[p] = 1;
                    progress++;
                    arrange404();
                    c_sfx(progress == 3 ? SFX_LEVEL : SFX_COIN);
                    say(progress == 3 ? "EXIT OPEN." :
                        progress == 1 ? "ONE." : "TWO.", 2.0f);
                } else {
                    memset(plate_hit, 0, sizeof plate_hit);
                    progress = 0;
                    arrange404();
                    c_shake(5); c_sfx(SFX_ERROR);
                    say("WRONG. RESET.", 1.6f);
                }
            }
        }
        sent_a += dt * 0.5f;
        sent_x = cosf(sent_a) * 5.2f;
        sent_z = -1.0f + sinf(sent_a) * 4.6f;
        if (t3_dist2(px, pz, sent_x, sent_z) < 1.7f * 1.7f) {
            hit(20, sent_x, sent_z);
        }
        if (progress == 3 && near(0, -room_d + 2.0f, 1.8f)) { won = 1; c_sfx(SFX_LEVEL); }
    } else if (mode == 1) {
        if (in.confirm || in.action) {
            int v = -1;
            for (int i = 0; i < 3; i++) if (near(valve_x[i], valve_z[i], 1.45f)) { v = i; break; }
            if (v >= 0 && valve_step < 3) {
                if (v == valve_order[valve_step]) {
                    valve_step++;
                    progress = valve_step;
                    c_sfx(valve_step == 3 ? SFX_LEVEL : SFX_COIN);
                    say(valve_step == 3 ? "TANK FULL." :
                        valve_step == 1 ? "FLOW 1." : "FLOW 2.", 1.8f);
                } else {
                    valve_step = 0; progress = 0;
                    c_shake(5); c_sfx(SFX_ERROR);
                    say("RESET.", 1.6f);
                }
            }
        }
        if (valve_step == 3 && near(0, -room_d + 2.0f, 1.8f)) { won = 1; c_sfx(SFX_LEVEL); }
    } else if (mode == 2) {
        for (int i = 0; i < 3; i++)
            if (!mir_lit[i] && mir_ang[i] == mir_tgt[i]) {
                mir_lit[i] = 1; progress++;
                c_sfx(SFX_LOCK);
                say(progress == 3 ? "ALL BEAMS." : "BEAM LIT.", 1.5f);
            }
        if (progress == 3) { won = 1; c_sfx(SFX_LEVEL); }
    } else if (mode == 3) {
        if (in.confirm || in.action) {
            int g = -1;
            for (int i = 0; i < 4; i++) if (!glyph_got[i] && near(glyph_x[i], glyph_z[i], 1.45f)) { g = i; break; }
            if (g >= 0) {
                glyph_got[g] = 1; progress++;
                oxygen += 5; if (oxygen > 100) oxygen = 100;
                c_sfx(SFX_COIN);
                say(progress == 4 ? "ALL GLYPHS." : "SCANNED.", 1.5f);
            }
        }
        sent_a += dt * 0.42f;
        sent_x = sinf(sent_a) * 6.0f;
        sent_z = cosf(sent_a * 0.63f) * 3.2f;
        float d2 = t3_dist2(px, pz, sent_x, sent_z);
        oxygen -= (0.55f + (d2 < 12.25f ? 6.5f : 0)) * dt;
        if (d2 < 1.55f * 1.55f) hit(22, sent_x, sent_z);
        if (oxygen <= 0) { oxygen = 0; over = 1; c_sfx(SFX_GAME_OVER); }
        if (health <= 0) over = 1;
        if (progress == 4 && near(0, room_d - 2.0f, 1.8f)) { won = 1; c_sfx(SFX_LEVEL); }
    } else {
        if (in.action) {
            if (near(pad_x[0], pad_z[0], 1.5f)) {
                pscale = 2.0f; c_sfx(SFX_LEVEL); say("GIANT.", 1.5f);
            } else if (near(pad_x[1], pad_z[1], 1.5f)) {
                pscale = 0.5f; c_sfx(SFX_COIN); say("TINY.", 1.5f);
            }
        }
        if (in.confirm) {
            int k = -1;
            for (int i = 0; i < 3; i++) if (!key_got[i] && near(key_x[i], key_z[i], 1.9f)) { k = i; break; }
            if (k >= 0) {
                if (k > 0 && pscale < 1.5f) { c_sfx(SFX_ERROR); say("GROW FIRST.", 1.4f); }
                else if (k == 0 && pscale > 1.0f) { c_sfx(SFX_ERROR); say("SHRINK FIRST.", 1.4f); }
                else {
                    key_got[k] = 1; progress++;
                    c_sfx(SFX_COIN);
                    say(progress == 3 ? "ALL KEYS." : "KEY.", 1.5f);
                }
            }
        }
        if (progress == 3 && near(0, -room_d + 2.0f, 1.8f)) { won = 1; c_sfx(SFX_LEVEL); }
    }
}

void puzzle3d_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) puzzle3d_kit_init(mode);
        return;
    }
    if (in.restart) { puzzle3d_kit_init(mode); return; }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.action || in.confirm) intro_t = 0;
        return;
    }
    anim += dt;
    if (msg_t > 0) msg_t -= dt;
    if (hurt_t > 0) hurt_t -= dt;

    int mi = -1;
    if (mode == 2) for (int i = 0; i < 3; i++) if (!mir_lit[i] && near(mir_x[i], mir_z[i], 1.7f)) { mi = i; break; }
    if (mi >= 0 && (in.left_pressed || in.right_pressed)) {
        mir_ang[mi] = (mir_ang[mi] + (in.right_pressed ? 1 : 3)) & 3;
        c_sfx(SFX_TICK);
    } else {
        yaw += ((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 2.15f * dt;
    }

    float fwd = (float)((in.up ? 1 : 0) - (in.down ? 1 : 0));
    float sp = mode == 4 ? 2.2f + pscale * 0.9f : 3.3f;
    float dx = cosf(yaw) * fwd * sp * dt;
    float dz = sinf(yaw) * fwd * sp * dt;
    if (!blocked(px + dx, pz)) px += dx;
    if (!blocked(px, pz + dz)) pz += dz;

    do_mode(in, dt);
}

// --- drawing ---------------------------------------------------------------
static const Color floors[5] = {
    { 118, 92, 122, 255 }, { 92, 138, 136, 255 }, { 132, 116, 158, 255 },
    { 44, 50, 76, 255 }, { 170, 136, 118, 255 }
};
static void draw_shell(void) {
    t3_pack_load(&pack, 3);
    Color fl = floors[mode], wl = (Color){ 150, 140, 160, 255 };
    t3_floor(pack.tex[0], 0, 0, room_w * 2, room_d * 2, 2.0f, fl);
    t3_box(pack.tex[1], 0, 0, -room_d + 0.3f, room_w * 2, NH, 0.6f, 2.0f, wl);
    t3_box(pack.tex[1], 0, 0, room_d - 0.3f, room_w * 2, NH, 0.6f, 2.0f, wl);
    t3_box(pack.tex[1], -room_w + 0.3f, 0, 0, 0.6f, NH, room_d * 2, 2.0f, wl);
    t3_box(pack.tex[1], room_w - 0.3f, 0, 0, 0.6f, NH, room_d * 2, 2.0f, wl);
    for (int i = 0; i < nwall; i++) {
        Wall *w = &wall[i];
        if (w->h < 2.0f)
            t3_box(pack.tex[1], w->x, 1.35f, w->z, w->w, NH - 1.35f, w->d, 1.2f, wl);
        else
            t3_box(pack.tex[1], w->x, 0, w->z, w->w, w->h, w->d, 1.2f, wl);
    }
}

static void draw_exit(float z, Color c) {
    t3_box(pack.tex[2], 0, 0, z, 2.4f, 2.5f, 0.25f, 1.2f, c);
}

static void draw404(void) {
    for (int i = 0; i < 3; i++) {
        Color pc = plate_hit[i] ? P_SAGE : (i == progress ? P_BUTTER : P_ROSE);
        t3_box(pack.tex[2], plate_x[i], 0.05f, plate_z[i], 1.2f, 0.14f, 1.2f, 0.7f, pc);
    }
    DrawSphere((Vector3){ sent_x, 1.35f, sent_z }, 0.55f, P_ROSE);
    DrawSphere((Vector3){ sent_x, 1.4f, sent_z - 0.5f }, 0.16f, P_BUTTER);
    DrawCubeWires((Vector3){ sent_x, 1.35f, sent_z }, 1.15f, 1.15f, 1.15f, P_CREAM);
    draw_exit(-room_d + 0.9f, progress == 3 ? P_MINT : P_PLUM2);
}

static void draw_salt(void) {
    for (int i = 0; i < 3; i++) {
        Color wc = valve_step < 3 && valve_order[valve_step] == i ? P_BUTTER : P_ROSE;
        t3_box(pack.tex[2], valve_x[i], 0, valve_z[i], 1.0f, 0.9f, 1.0f, 1.0f, P_PLUM2);
        DrawCylinderEx((Vector3){ valve_x[i] - 0.5f, 1.25f, valve_z[i] },
                       (Vector3){ valve_x[i] + 0.5f, 1.25f, valve_z[i] }, 0.34f, 0.34f, 8, wc);
    }
    t3_box(pack.tex[2], -room_w + 0.65f, 1.5f, -1.0f, 0.12f, 2.0f, 4.4f, 1.2f, P_PLUM2);
    for (int k = 0; k < 3; k++)
        DrawCube((Vector3){ -room_w + 0.92f, 1.8f + valve_order[k] * 0.35f, -2.3f + k * 1.3f },
                 0.14f, 0.22f, 0.22f, P_BUTTER);
    DrawCylinder((Vector3){ 0, 0, -9.4f }, 1.45f, 1.45f, 2.9f, 10, P_PLUM2);
    if (valve_step > 0)
        DrawCylinder((Vector3){ 0, 0.1f, -9.4f }, 1.2f, 1.2f, 2.6f * valve_step / 3.0f, 10, P_SKY);
    draw_exit(-room_d + 0.9f, valve_step == 3 ? P_MINT : P_PLUM2);
}

static void draw_beam(Vector3 a, Vector3 b, Color c, float r) {
    DrawCylinderEx(a, b, r, r, 6, c);
}

static void draw_light(void) {
    t3_box(pack.tex[2], 0, 0, 0, 1.2f, 0.5f, 1.2f, 1.0f, P_PLUM2);
    DrawCylinder((Vector3){ 0, 0.5f, 0 }, 0.22f, 0.3f, 1.15f, 8, P_CREAM2);
    DrawSphere((Vector3){ 0, 1.72f, 0 }, 0.23f, P_BUTTER);
    for (int i = 0; i < 3; i++) {
        Color mc = mir_lit[i] ? P_MINT : P_SKY;
        draw_beam((Vector3){ 0, 1.72f, 0 }, (Vector3){ mir_x[i], 1.55f, mir_z[i] }, P_BUTTER, 0.022f);
        t3_box(pack.tex[2], mir_x[i], 0, mir_z[i], 1.0f, 0.8f, 1.0f, 1.0f, P_PLUM2);
        DrawCube((Vector3){ mir_x[i], 1.5f, mir_z[i] }, 0.32f, 1.25f, 1.25f, mc);
        float a = (float)mir_ang[i] * T3_PI * 0.5f;
        DrawLine3D((Vector3){ mir_x[i], 1.5f, mir_z[i] },
                   (Vector3){ mir_x[i] + cosf(a) * 1.1f, 1.5f, mir_z[i] + sinf(a) * 1.1f }, P_BUTTER);
        t3_box(pack.tex[2], rec_x[i], 0, rec_z[i], 0.9f, 0.7f, 0.9f, 1.0f, P_PLUM2);
        DrawSphere((Vector3){ rec_x[i], 1.35f, rec_z[i] }, mir_lit[i] ? 0.38f : 0.24f,
                   mir_lit[i] ? P_BUTTER : P_PLUM2);
        if (mir_lit[i])
            draw_beam((Vector3){ mir_x[i], 1.55f, mir_z[i] }, (Vector3){ rec_x[i], 1.35f, rec_z[i] }, P_MINT, 0.04f);
    }
}

static void draw_archive(void) {
    for (int i = 0; i < 4; i++) {
        Color gc = glyph_got[i] ? P_PLUM2 : P_SKY;
        t3_box(pack.tex[2], glyph_x[i], 0, glyph_z[i], 0.8f, 1.0f, 0.8f, 1.0f, P_PLUM);
        if (!glyph_got[i])
            DrawSphere((Vector3){ glyph_x[i], 1.45f + sinf(anim * 1.6f + i) * 0.12f, glyph_z[i] }, 0.32f, gc);
        else
            DrawCube((Vector3){ glyph_x[i], 1.1f, glyph_z[i] }, 0.22f, 0.22f, 0.22f, gc);
    }
    DrawSphere((Vector3){ sent_x, 1.5f, sent_z }, 0.62f, (Color){ 18, 18, 30, 255 });
    DrawSphere((Vector3){ sent_x, 1.55f, sent_z - 0.55f }, 0.14f, C_DANGER);
    draw_exit(room_d - 0.9f, progress == 4 ? P_MINT : P_PLUM2);
}

static void draw_scale(void) {
    for (int i = 0; i < 2; i++) {
        Color pc = i == 0 ? P_ROSE : P_SKY;
        DrawCylinder((Vector3){ pad_x[i], 0.04f, pad_z[i] }, 1.1f, 1.1f, 0.08f, 12, pc);
    }
    for (int i = 0; i < 3; i++) {
        float ky = i == 0 ? 1.1f : 2.85f;
        if (i == 0) t3_box(pack.tex[2], key_x[i], 0, key_z[i], 0.8f, 0.9f, 0.8f, 1.0f, P_PLUM2);
        else t3_box(pack.tex[2], key_x[i], 2.5f, key_z[i], 1.1f, 0.12f, 1.1f, 1.0f, P_PLUM2);
        if (!key_got[i])
            DrawCube((Vector3){ key_x[i], ky, key_z[i] }, 0.36f, 0.22f, 0.14f,
                     i == 0 ? P_SKY : P_BUTTER);
    }
    draw_exit(-room_d + 0.9f, progress == 3 ? P_MINT : P_PLUM2);
}

static void draw_overlays(void) {
    Color ac = mode == 0 ? P_ROSE : mode == 1 ? P_MINT : mode == 2 ? P_LAVENDER :
               mode == 3 ? P_SKY : P_BUTTER;
    c_rect(0, 0, SCREEN_W, 31, (Color){ 8, 8, 16, 232 });
    c_rect(0, 31, SCREEN_W, 2, ac);
    c_text_scale(gname[mode], 6, 7, 1, P_CREAM);
    const char *obj = mode == 0 ? TextFormat("PLATES %d/3   EXIT %s", progress, progress == 3 ? "OPEN" : "LOCKED") :
                      mode == 1 ? TextFormat("ORDER %d-%d-%d   FLOW %d/3", valve_order[0] + 1,
                                             valve_order[1] + 1, valve_order[2] + 1, progress) :
                      mode == 2 ? TextFormat("BEAMS %d/3", progress) :
                      mode == 3 ? TextFormat("GLYPHS %d/4   O2 %d", progress, (int)oxygen) :
                      TextFormat("KEYS %d/3   SIZE %s", progress, pscale > 1.2f ? "GIANT" : "TINY");
    c_text_scale(obj, SCREEN_W - c_text_width(obj, 1) - 7, 7, 1, P_BUTTER);

    if (mode == 0 || mode == 3) {
        float v = mode == 0 ? health : oxygen;
        c_rect(6, 20, 92, 6, (Color){ 20, 20, 30, 255 });
        c_rect(6, 20, 92 * v / 100.0f, 6, v > 30 ? ac : C_DANGER);
    }

    const char *hint = "";
    if (mode == 0) {
        for (int i = 0; i < 3; i++) if (near(plate_x[i], plate_z[i], 1.35f)) hint = "ENTER: PRESS PLATE";
    } else if (mode == 1) {
        for (int i = 0; i < 3; i++) if (near(valve_x[i], valve_z[i], 1.45f)) hint = "ENTER: TURN VALVE";
    } else if (mode == 2) {
        for (int i = 0; i < 3; i++) if (!mir_lit[i] && near(mir_x[i], mir_z[i], 1.7f)) hint = "LEFT/RIGHT: ROTATE MIRROR";
    } else if (mode == 3) {
        for (int i = 0; i < 4; i++) if (!glyph_got[i] && near(glyph_x[i], glyph_z[i], 1.45f)) hint = "ENTER: SCAN GLYPH";
    } else {
        if (near(pad_x[0], pad_z[0], 1.5f)) hint = "SPACE: GROW";
        else if (near(pad_x[1], pad_z[1], 1.5f)) hint = "SPACE: SHRINK";
        for (int i = 0; i < 3; i++) if (!key_got[i] && near(key_x[i], key_z[i], 1.9f))
            hint = i ? "ENTER: TAKE HIGH KEY" : "ENTER: TAKE KEY";
    }
    if (hint[0]) c_text_center(hint, 240, 39, 8, P_CREAM);
    if (msg_t > 0) {
        c_rect(110, 54, 260, 18, (Color){ 8, 8, 16, 225 });
        c_text_center(msg, 240, 58, 8, P_CREAM2);
    }

    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 5, 5, 12, 245 });
        c_text_center(gname[mode], 240, 56, 30, ac);
        c_text_center(gchar[mode], 240, 96, 14, P_CREAM);
        c_text_center(gintro[mode], 240, 138, 8, P_CREAM2);
        c_text_center("ENTER BEGIN", 240, 190, 8, P_MINT);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 5, 5, 12, 232 });
        c_rect(82, 68, 316, 132, P_CREAM);
        c_text_center(won ? "COMPLETE" : "FAILED", 240, 84, 24, won ? P_SAGE : P_ROSE);
        c_text_center(gchar[mode], 240, 118, 12, P_PLUM);
        c_text_center(won ? gend[mode] : "The room keeps what it catches.", 240, 144, 8, P_PLUM2);
        c_text_center("R / ENTER TO PLAY AGAIN", 240, 176, 8, P_PLUM2);
    }
}

void puzzle3d_kit_draw(void) {
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H,
                           mode == 3 ? (Color){ 4, 5, 12, 255 } : (Color){ 16, 12, 24, 255 },
                           mode == 3 ? (Color){ 10, 12, 24, 255 } : (Color){ 34, 24, 38, 255 });
    float eye = mode == 4 ? 0.55f + pscale * 0.7f : 1.55f;
    Camera3D cam = { 0 };
    cam.position = (Vector3){ px, eye, pz };
    cam.target = (Vector3){ px + cosf(yaw) * 6, eye - 0.1f, pz + sinf(yaw) * 6 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 74;
    cam.projection = CAMERA_PERSPECTIVE;
    BeginMode3D(cam);
    draw_shell();
    if (mode == 0) draw404();
    else if (mode == 1) draw_salt();
    else if (mode == 2) draw_light();
    else if (mode == 3) draw_archive();
    else draw_scale();
    EndMode3D();
    if (mode == 3) {
        c_rect(0, 0, SCREEN_W, 32, (Color){ 2, 3, 8, 90 });
        c_rect(0, SCREEN_H - 30, SCREEN_W, 30, (Color){ 2, 3, 8, 90 });
        c_rect(0, 0, 52, SCREEN_H, (Color){ 2, 3, 8, 110 });
        c_rect(SCREEN_W - 52, 0, 52, SCREEN_H, (Color){ 2, 3, 8, 110 });
    }
    draw_overlays();
}

const char *puzzle3d_kit_hud(void) { return gname[mode]; }
