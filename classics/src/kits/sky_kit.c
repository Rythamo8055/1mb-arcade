#include "sky_kit.h"
#include "rlgl.h"
#include <math.h>
#include <string.h>

// Sky Drift — an original C/raylib study of the Skydreams techniques:
// perspective divide, projection-only curves, a squared vertical lift,
// painter order, three-shape blocks, a 7-wide row grid, a stacked-circle
// marble, a projected shadow and a striped star sky. No TinyCode code copied.

#define SKY_W 960
#define SKY_H 540
#define LANES 7
#define RING 256
#define LOOKAHEAD 50
#define CAM_DIST 3.0f
#define HORIZON (SKY_H * 0.5f)

static const SkyConfig *C;
static unsigned char track[RING][LANES];
static int generated;
static int sx, sw, gap;
static unsigned rng;

static float px, py, vy, pz, speed;
static bool grounded, over;
static bool preview_mode;
static int best, milestone;

static unsigned rnd(void) {
    rng = rng * 1664525u + 1013904223u;
    return rng >> 8;
}

static int clampi(int v, int a, int b) {
    return v < a ? a : v > b ? b : v;
}

static float clampf(float v, float a, float b) {
    return v < a ? a : v > b ? b : v;
}

static void gen_row(void) {
    int r = generated;
    unsigned char *row = track[r % RING];
    memset(row, 0, LANES);

    if (preview_mode) {
        sx = 1; sw = 5; gap = 0;
        for (int j = sx; j < sx + sw; j++) row[j] = 1;
        generated++;
        return;
    }

    // A wide, safe start platform.
    if (r < 22) {
        for (int j = 0; j < LANES; j++) row[j] = 1;
        sx = 2; sw = 5; gap = 0;
        generated++;
        return;
    }

    // Gaps are back: they get a little more frequent with distance.
    if (gap == 0 && (rnd() % 100) < (unsigned)(10 + (r / 240 > 12 ? 12 : r / 240))) {
        gap = 2 + (int)(rnd() % 3);
    }
    bool gap_row = gap > 0;
    if (gap_row) gap--;

    if (!gap_row && (rnd() % 100) < 10) {
        int nw = 4 + (int)(rnd() % 3);
        int ns = sx + (int)(rnd() % 3) - 1;
        sw = nw;
        sx = clampi(ns, 0, LANES - sw);
    }

    int hole_pct = 6 + (r / 120 > 12 ? 12 : r / 120);
    for (int j = 0; j < LANES; j++) {
        bool in_track = !gap_row && j >= sx && j < sx + sw;
        bool stray = (rnd() % 100) < 8;
        bool hole = (int)(rnd() % 100) < hole_pct;
        row[j] = (stray || (in_track && !hole)) ? 1 : 0;
    }

    generated++;
}

static void ensure_rows(int upto) {
    while (generated <= upto) gen_row();
}

static int cell(int r, int lane) {
    if (r < 0 || lane < 0 || lane >= LANES || r >= generated) return 0;
    return track[r % RING][lane];
}

// The whole curve lives here, not in the track data. The sideways and
// vertical pushes both grow with the square of the distance from the player.
static void project(float wx, float wy, float wz, float *sx_out, float *sy_out, float *scale) {
    float d = wz - (pz - CAM_DIST);
    if (d < 0.25f) d = 0.25f;
    float s = C->focal * SKY_H / d;
    float off = d - CAM_DIST;
    float bend = off * off * 0.015f * cosf((pz + d) / 49.0f + 0.7f);
    float lift = d * d * 0.0035f;
    *sx_out = SKY_W * 0.5f + (wx - px + bend) * s;
    *sy_out = HORIZON + (C->cam_height - wy - lift) * s;
    *scale = s;
}

static void tri(float ax, float ay, float bx, float by, float cx, float cy, Color c) {
    float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
    if (area < 0) {
        DrawTriangle((Vector2){ ax, ay }, (Vector2){ cx, cy }, (Vector2){ bx, by }, c);
    } else {
        DrawTriangle((Vector2){ ax, ay }, (Vector2){ bx, by }, (Vector2){ cx, cy }, c);
    }
}

// Continuous road: side walls are drawn only where a tile has no neighbour.
// Tops are drawn in a second pass so the checkerboard surface stays unbroken.
static void draw_side(int r, int j, int side) {
    float wx = (float)(side < 0 ? j : j + 1);
    float ax, ay, as, bx, by, bs, cx, cy, cs, dx, dy, ds;
    project(wx, 0, (float)r, &ax, &ay, &as);
    project(wx, 0, (float)r + 1, &bx, &by, &bs);
    project(wx, -1.35f, (float)r, &cx, &cy, &cs);
    project(wx, -1.35f, (float)r + 1, &dx, &dy, &ds);

    int seg = r / 48;
    float hue = fmodf(245.0f + seg * 20.0f, 360.0f);
    bool bright = ((r + j) & 1) != 0;
    Color wall = ColorFromHSV(hue + 10.0f, 0.42f, bright ? 0.34f : 0.28f);
    Color strip = ColorFromHSV(hue + 10.0f, 0.38f, bright ? 0.44f : 0.38f);

    tri(ax, ay, bx, by, dx, dy, wall);
    tri(ax, ay, dx, dy, cx, cy, wall);
    DrawLineEx((Vector2){ (ax + cx) * 0.5f, (ay + cy) * 0.5f },
               (Vector2){ (bx + dx) * 0.5f, (by + dy) * 0.5f },
               2.0f, strip);
    DrawLineEx((Vector2){ ax, ay }, (Vector2){ bx, by }, 2.0f,
               (Color){ 250, 240, 226, 150 });
}

static void draw_top(int r, int j) {
    float ax, ay, as, bx, by, bs, cx, cy, cs, dx, dy, ds;
    project((float)j, 0, (float)r, &ax, &ay, &as);
    project((float)j + 1, 0, (float)r, &bx, &by, &bs);
    project((float)j + 1, 0, (float)r + 1, &cx, &cy, &cs);
    project((float)j, 0, (float)r + 1, &dx, &dy, &ds);

    int seg = r / 48;
    float hue = fmodf(245.0f + seg * 20.0f, 360.0f);
    bool bright = ((r + j) & 1) != 0;
    Color top = bright ? P_CREAM : ColorFromHSV(hue, 0.34f, 0.82f);

    tri(ax, ay, bx, by, cx, cy, top);
    tri(ax, ay, cx, cy, dx, dy, top);
    DrawLineEx((Vector2){ ax, ay }, (Vector2){ bx, by }, 1.0f,
               (Color){ 250, 240, 226, 110 });
}

static void draw_sky(void) {
    // 500 stripes: a hue/lightness gradient with no gradient objects.
    for (int i = 0; i < 500; i++) {
        float k = (float)i / 500.0f;
        float hue = fmodf(150.0f + i * 0.11f + pz * 0.7f, 360.0f);
        Color c = ColorFromHSV(hue, 0.26f, 0.92f - 0.22f * k);
        int y = (int)(SKY_H * k);
        DrawRectangle(0, y, SKY_W, (int)(SKY_H / 500.0f) + 2, c);

        // One star per stripe; some are size zero, like the original trick.
        int sz = (i % 4);
        if (sz) {
            float x = fmodf((float)(i * i) + pz * (float)(i % 9 + 1), SKY_W);
            float y2 = fmodf((float)(i * 137) + pz * (float)(i % 5 + 1), SKY_H);
            DrawRectangle((int)x, (int)y2, sz, sz,
                          (Color){ 255, 248, 238, (unsigned char)(90 + (i % 5) * 32) });
        }
    }

    // A soft pastel sun behind the road.
    DrawCircleGradient((Vector2){ SKY_W * 0.78f, SKY_H * 0.19f }, 165.0f,
                       (Color){ 246, 214, 145, 55 }, BLANK);
    DrawCircleV((Vector2){ SKY_W * 0.78f, SKY_H * 0.19f }, 58.0f, P_BUTTER);
    DrawCircleV((Vector2){ SKY_W * 0.78f - 18.0f, SKY_H * 0.19f - 18.0f },
                18.0f, (Color){ 255, 235, 185, 255 });
}

static void draw_player(void) {
    int row = (int)(pz + 0.35f);
    int lane = (int)floorf(px);
    bool on = cell(row, lane) != 0;

    if (on) {
        float shx, shy, shs;
        project(px, 0, pz, &shx, &shy, &shs);
        DrawEllipse((int)shx, (int)shy, shs * 0.34f, shs * 0.11f,
                    (Color){ 26, 16, 32, 110 });
    }

    // 99 circles: a shaded marble with no lighting math.
    for (int i = 99; i > 0; i--) {
        float cx, cy, sc;
        project(px + 0.10f - i * 0.001f, py + 0.35f - i * 0.001f, pz, &cx, &cy, &sc);
        float rr = i * sc / 300.0f;
        float hue = fmodf(350.0f + pz * 0.4f - i * 0.25f, 360.0f);
        Color c = ColorFromHSV(hue, 0.40f, 0.96f - i * 0.0045f);
        DrawCircleV((Vector2){ cx, cy }, rr, c);
    }
}

static void draw_over(void) {
    c_rect(0, 0, SKY_W, SKY_H, (Color){ 37, 28, 46, 200 });
    c_rect(SKY_W * 0.5f - 280, 156, 560, 208, P_CREAM);
    c_rect_lines(SKY_W * 0.5f - 280, 156, 560, 208, 6, P_PLUM);
    c_text_center_scale("FELL OFF", SKY_W * 0.5f, 188, 7, P_ROSE);
    c_text_center_scale(TextFormat("DIST %d   BEST %d", (int)pz, best),
                        SKY_W * 0.5f, 272, 3, P_PLUM);
    c_text_center_scale("R TO RETRY", SKY_W * 0.5f, 316, 2, P_PLUM2);
}

void sky_kit_preview(void) {
    preview_mode = true;
    rng = 0x5eed1234u;
    generated = 0;
    sx = 2; sw = 5;
    px = 3.0f; py = 0; vy = 0; pz = 17.0f;
    speed = C->start_speed;
    grounded = true;
    over = false;
    milestone = 0;
    ensure_rows(RING - 1);
    ensure_rows((int)pz + LOOKAHEAD);
    preview_mode = false;
}

void sky_kit_init(const SkyConfig *cfg) {
    C = cfg;
    rng = 0x5eed1234u;
    generated = 0;
    sx = 2; sw = 5;
    px = 3.0f; py = 0; vy = 0; pz = 0;
    speed = C->start_speed;
    grounded = true;
    over = false;
    milestone = 0;
    ensure_rows(RING - 1);
    ensure_rows((int)pz + LOOKAHEAD);
}

void sky_kit_update(Input in, float dt) {
    if (over) {
        if (in.action || in.confirm || in.restart) {
            int keep = best;
            sky_kit_init(C);
            best = keep;
        }
        return;
    }

    float target = C->start_speed + pz * C->accel;
    if (target > C->max_speed) target = C->max_speed;
    speed += (target - speed) * fminf(1.0f, dt * 2.0f);
    pz += speed * dt;
    if ((int)pz > best) best = (int)pz;
    ensure_rows((int)pz + LOOKAHEAD);

    // Mouse drives sideways speed; keyboard is the fallback.
    if (in.mouse_moved || in.mouse_down) {
        float target_x = in.mouse_x * LANES;
        px += (target_x - px) * fminf(1.0f, dt * 10.0f);
    } else {
        if (in.left) px -= C->steer * dt;
        if (in.right) px += C->steer * dt;
    }
    px = clampf(px, -0.6f, LANES + 0.6f);

    bool want_jump = in.action || in.confirm || in.mouse_down;
    if (want_jump && grounded) {
        vy = C->jump;
        grounded = false;
        c_sfx(SFX_TICK);
    }

    if (!grounded) {
        vy -= C->gravity * dt;
        py += vy * dt;
    }

    int row = (int)(pz + 0.35f);
    int lane = (int)floorf(px);
    bool on = cell(row, lane) != 0;

    if (py <= 0.0f && on) {
        if (!grounded) {
            c_sfx(SFX_LOCK);
            c_shake(0.35f);
        }
        py = 0; vy = 0; grounded = true;
    } else if (grounded && !on) {
        grounded = false;
        c_sfx(SFX_TICK);
    }

    if (py < -1.4f) {
        over = true;
        if ((int)pz > best) best = (int)pz;
        c_sfx(SFX_GAME_OVER);
        c_shake(2.2f);
    }

    int ms = (int)pz / 100;
    if (ms > milestone) {
        milestone = ms;
        c_sfx(SFX_SCORE);
    }
}

void sky_kit_draw(void) {
    rlDisableBackfaceCulling();
    ensure_rows((int)pz + LOOKAHEAD);
    draw_sky();

    int far = (int)pz + LOOKAHEAD;
    int near = (int)pz;
    if (near < 0) near = 0;

    // Painter order: far rows first, near rows last.
    for (int r = far; r >= near; r--) {
        for (int j = 0; j < LANES; j++) {
            if (!cell(r, j)) continue;
            if (!cell(r, j - 1)) draw_side(r, j, -1);
            if (!cell(r, j + 1)) draw_side(r, j, 1);
        }
    }
    for (int r = far; r >= near; r--) {
        for (int j = 0; j < LANES; j++) {
            if (cell(r, j)) draw_top(r, j);
        }
    }

    draw_player();
    if (over) draw_over();
}

const char *sky_kit_hud(void) {
    return TextFormat("DIST %d   BEST %d", (int)pz, best);
}
