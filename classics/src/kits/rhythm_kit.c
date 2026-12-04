#include "rhythm_kit.h"

#define MAXN 64
#define LANES 4
#define HITY 218.0f
#define TRAVEL 2.0f

typedef struct { float t; int lane, state; } Note;
static Note notes[MAXN];
static float now, spawn_t, flash[LANES];
static int score, combo, best_combo, misses, spawned;
static bool over;

void rhythm_kit_init(void) {
    for (int i = 0; i < MAXN; i++) notes[i].state = -1;
    now = 0; spawn_t = 0.35f; score = combo = best_combo = misses = spawned = 0;
    for (int i = 0; i < LANES; i++) flash[i] = 0;
    over = false;
}

static void spawn_note(void) {
    int lane = (spawned * 3 + 1) % LANES;
    if (spawned % 5 == 0) lane = (lane + 2) % LANES;
    for (int i = 0; i < MAXN; i++) if (notes[i].state < 0) {
        notes[i].t = now + TRAVEL;
        notes[i].lane = lane;
        notes[i].state = 0;
        spawned++;
        return;
    }
}

static void hit_lane(int lane) {
    flash[lane] = 0.12f;
    int best = -1;
    float bd = 0.19f;
    for (int i = 0; i < MAXN; i++) if (notes[i].state == 0 && notes[i].lane == lane) {
        float d = notes[i].t - now;
        if (d < 0) d = -d;
        if (d < bd) { bd = d; best = i; }
    }
    if (best >= 0) {
        notes[best].state = 1;
        score += 10 + combo * 2;
        combo++;
        if (combo > best_combo) best_combo = combo;
        c_sfx(SFX_SCORE);
    } else {
        combo = 0;
        c_sfx(SFX_ERROR);
    }
}

void rhythm_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm || in.action) rhythm_kit_init();
        return;
    }
    if (in.restart) { rhythm_kit_init(); return; }
    now += dt;
    for (int i = 0; i < LANES; i++) if (flash[i] > 0) flash[i] -= dt;
    spawn_t -= dt;
    if (spawn_t <= 0) { spawn_note(); spawn_t = 0.44f; }

    for (int i = 0; i < MAXN; i++) if (notes[i].state == 0 && now > notes[i].t + 0.18f) {
        notes[i].state = 2;
        combo = 0;
        misses++;
    }

    if (in.one || in.left_pressed) hit_lane(0);
    if (in.two || in.down_pressed) hit_lane(1);
    if (in.three || in.up_pressed) hit_lane(2);
    if (in.four || in.right_pressed) hit_lane(3);

    if (now >= 40.0f) { over = true; c_sfx(SFX_LEVEL); }
}

static Color lane_color(int i) {
    Color c[4] = { P_ROSE, P_PEACH, P_MINT, P_SKY };
    return c[i];
}

void rhythm_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    float lw = SCREEN_W / 4.0f;
    for (int i = 0; i < LANES; i++) {
        Color c = lane_color(i);
        c_rect(i * lw, 36, lw - 2, SCREEN_H - 36, (Color){ 76, 59, 84, 255 });
        c_rect(i * lw + 4, 36, 2, SCREEN_H - 36, (Color){ c.r, c.g, c.b, 70 });
        c_rect(i * lw, HITY - 2, lw - 2, 4, c);
        if (flash[i] > 0) c_rect(i * lw + 2, HITY - 34, lw - 6, 30, (Color){ c.r, c.g, c.b, 55 });
        c_text_center_scale(TextFormat("%d", i + 1), i * lw + lw * 0.5f, 244, 1, c);
    }
    for (int i = 0; i < MAXN; i++) if (notes[i].state == 0) {
        float y = HITY - (notes[i].t - now) * 120.0f;
        if (y < 30 || y > SCREEN_H) continue;
        Color c = lane_color(notes[i].lane);
        c_rect(notes[i].lane * lw + 8, y, lw - 18, 10, c);
        c_rect(notes[i].lane * lw + 10, y + 2, lw - 22, 2, P_CREAM);
    }
    c_text_center(TextFormat("%d", score), 240, 6, 24, P_CREAM);
    c_text_center(TextFormat("COMBO %d", combo), 240, 30, 8, P_BUTTER);
    c_text_center(TextFormat("%d%%", (int)(now / 40.0f * 100)), 450, 8, 8, P_PLUM2);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(120, 82, 240, 100, P_CREAM);
        c_rect_lines(120, 82, 240, 100, 3, P_PLUM);
        c_text_center("SET COMPLETE", 240, 98, 24, P_SAGE);
        c_text_center(TextFormat("SCORE %d  BEST COMBO %d", score, best_combo), 240, 136, 8, P_PLUM);
        c_text_center("R TO PLAY AGAIN", 240, 156, 8, P_PLUM2);
    }
}

const char *rhythm_kit_hud(void) {
    return TextFormat("SCORE %d   COMBO %d   MISS %d", score, combo, misses);
}
