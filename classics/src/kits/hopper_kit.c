#include "hopper_kit.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define COLS 15
#define ROWS 15
#define CW 28
#define CH 16
#define OX 30
#define OY 20

typedef struct { float x, w, speed; int type; } Obj; // 0 car, 1 log, 2 turtle, 3 gator

static Obj river[5][4], road[6][4];
static bool home[5];
static int frog_col, frog_row, lives, score, level, homes, timer_frames;
static bool over, riding;
static float frog_x;
static int ride_row, ride_obj;
static int fly_home;
static float level_speed;

static float row_y(int r) { return OY + r * CH; }

static void make_obj(Obj *o, int type, int i, float speed) {
    o->type = type;
    o->w = (type == 0 ? 1 + (i & 1) : 2 + (i % 2)) * CW;
    o->speed = speed;
    o->x = -o->w + i * (SCREEN_W / 3.0f);
}

static void reset_homes(void) {
    for (int i = 0; i < 5; i++) home[i] = false;
    homes = 0;
    fly_home = core_rnd() % 5;
}

// Traffic is generated from the level number; there is no final level.
static void build_level(int lv) {
    level = lv;
    level_speed = 1.0f + (lv - 1) * 0.08f;
    if (level_speed > 2.6f) level_speed = 2.6f;
    for (int r = 0; r < 5; r++) for (int i = 0; i < 4; i++) {
        int type = (r == 2 && (i + lv) % 4 == 0) ? 3 :
                   (r == 4 && (i + lv) % 5 == 0) ? 4 :
                   ((r + i + lv) & 1) ? 1 : 2;
        float base = (r & 1) ? 26.0f : -32.0f;
        float sp = base * (1.0f + r * 0.08f) *
                   (0.85f + 0.30f * sinf(lv * 1.7f + r * 1.1f + i * 0.8f));
        make_obj(&river[r][i], type, i, sp);
        float span = SCREEN_W + river[r][i].w * 2;
        river[r][i].x = -river[r][i].w + fmodf(i * 137.0f + lv * 53.0f + r * 29.0f, span);
    }
    for (int r = 0; r < 6; r++) for (int i = 0; i < 4; i++) {
        float base = (r & 1) ? 45.0f : -55.0f;
        float sp = base * (1.0f + r * 0.05f) *
                   (0.90f + 0.20f * sinf(lv * 2.1f + r * 0.7f + i * 1.3f));
        make_obj(&road[r][i], 0, i, sp);
        float span = SCREEN_W + road[r][i].w * 2;
        road[r][i].x = -road[r][i].w + fmodf(i * 149.0f + lv * 41.0f + r * 31.0f, span);
    }
}

static void respawn(void) {
    frog_col = 7; frog_row = 14;
    frog_x = OX + frog_col * CW;
    timer_frames = 30 * 60;
    riding = false;
}

void hopper_kit_init(void) {
    score = 0; lives = 3; over = false;
    build_level(1);
    reset_homes();
    respawn();
}

static void lose_life(void) {
    lives--;
    c_sfx(SFX_GAME_OVER);
    c_shake(1.6f);
    if (lives <= 0) over = true;
    else respawn();
}

static void update_obj(Obj *o, float dt) {
    o->x += o->speed * level_speed * dt;
    if (o->speed > 0 && o->x > SCREEN_W) o->x = -o->w;
    if (o->speed < 0 && o->x + o->w < 0) o->x = SCREEN_W;
}

static bool on_obj(Obj *o, float x) { return x + CW * 0.5f > o->x && x + CW * 0.5f < o->x + o->w; }

static void home_reached(void) {
    int best = -1, bd = 999;
    for (int i = 0; i < 5; i++) {
        int c = 1 + i * 3;
        int d = abs(frog_col - c);
        if (d < bd) { bd = d; best = i; }
    }
    if (best < 0 || home[best] || bd > 1) { lose_life(); return; }
    home[best] = true; homes++;
    score += 50;
    if (best == fly_home) score += 200;
    int bonus = (timer_frames / 30) * 10;
    score += bonus;
    c_sfx(SFX_SCORE);
    if (homes >= 5) {
        score += 1000;
        level++;
        build_level(level);
        reset_homes();
        c_sfx(SFX_LEVEL);
        respawn();
        return;
    }
    respawn();
}

void hopper_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) hopper_kit_init();
        return;
    }
    timer_frames -= (int)(dt * 60);
    if (timer_frames <= 0) { lose_life(); if (over) return; }

    for (int r = 0; r < 5; r++) for (int i = 0; i < 4; i++) update_obj(&river[r][i], dt);
    for (int r = 0; r < 6; r++) for (int i = 0; i < 4; i++) update_obj(&road[r][i], dt);

    if (riding) {
        Obj *o = &river[ride_row][ride_obj];
        frog_x += o->speed * level_speed * dt;
        if (frog_x < OX - CW || frog_x > OX + COLS * CW) { lose_life(); return; }
    }

    bool moved = false;
    if (in.up_pressed) { frog_row--; score += 10; moved = true; }
    else if (in.down_pressed) { frog_row++; moved = true; }
    else if (in.left_pressed) { frog_col--; moved = true; }
    else if (in.right_pressed) { frog_col++; moved = true; }
    if (moved) {
        if (frog_col < 0) frog_col = 0;
        if (frog_col >= COLS) frog_col = COLS - 1;
        if (frog_row < 0) frog_row = 0;
        if (frog_row >= ROWS) frog_row = ROWS - 1;
        frog_x = OX + frog_col * CW;
        riding = false;
        c_sfx(SFX_MOVE);
        if (frog_row == 0) { home_reached(); return; }
    }

    int row = frog_row;
    if (row >= 1 && row <= 5) {
        int rr = row - 1;
        bool safe = false;
        for (int i = 0; i < 4; i++) if (on_obj(&river[rr][i], frog_x)) {
            if (river[rr][i].type == 3) { lose_life(); return; }
            if (river[rr][i].type == 4) {
                score += 200;
                river[rr][i].type = 1;
                c_sfx(SFX_COIN);
            }
            safe = true;
            if (!riding) { riding = true; ride_row = rr; ride_obj = i; }
            break;
        }
        if (!safe) { lose_life(); return; }
    } else {
        riding = false;
        if (row >= 7 && row <= 12) {
            int rr = row - 7;
            for (int i = 0; i < 4; i++) if (on_obj(&road[rr][i], frog_x)) { lose_life(); return; }
        }
    }
}

void hopper_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_CREAM);
    c_rect(OX, OY, COLS * CW, CH, P_MINT);
    c_rect(OX, OY + CH * 6, COLS * CW, CH, P_CREAM2);
    c_rect(OX, OY + CH * 13, COLS * CW, CH, P_MINT);

    for (int r = 1; r <= 5; r++) c_rect(OX, row_y(r), COLS * CW, CH, P_SKY);
    for (int r = 7; r <= 12; r++) c_rect(OX, row_y(r), COLS * CW, CH, P_PLUM);

    for (int i = 0; i < 5; i++) {
        int c = 1 + i * 3;
        c_rect(OX + c * CW, OY + 2, CW * 2, CH - 4, home[i] ? P_ROSE : P_CREAM);
        c_rect_lines(OX + c * CW, OY + 2, CW * 2, CH - 4, 1, P_PLUM2);
        if (i == fly_home && !home[i]) c_rect(OX + c * CW + 8, OY + 5, 8, 6, P_BUTTER);
    }

    for (int r = 0; r < 5; r++) for (int i = 0; i < 4; i++) {
        Obj *o = &river[r][i];
        Color col = o->type == 3 ? P_ROSE : o->type == 4 ? P_PEACH : o->type == 2 ? P_MINT : P_BUTTER;
        c_rect(o->x, row_y(r + 1) + 2, o->w, CH - 4, col);
        c_rect_lines(o->x, row_y(r + 1) + 2, o->w, CH - 4, 1, P_PLUM2);
        if (o->type == 4) {
            c_rect(o->x + o->w * 0.5f - 4, row_y(r + 1) + 4, 8, 6, P_SAGE);
            c_rect(o->x + o->w * 0.5f - 2, row_y(r + 1) + 5, 1, 1, P_CREAM);
            c_rect(o->x + o->w * 0.5f + 1, row_y(r + 1) + 5, 1, 1, P_CREAM);
        }
    }
    for (int r = 0; r < 6; r++) for (int i = 0; i < 4; i++) {
        Obj *o = &road[r][i];
        c_rect(o->x, row_y(r + 7) + 3, o->w, CH - 6, (i & 1) ? P_PEACH : P_LAVENDER);
        c_rect(o->x + 2, row_y(r + 7) + 4, o->w - 4, 2, P_CREAM);
    }

    int fy = OY + frog_row * CH;
    c_rect(frog_x + 5, fy + 2, CW - 10, CH - 4, P_SAGE);
    c_rect(frog_x + 9, fy + 3, 3, 2, P_CREAM);
    c_rect(frog_x + 16, fy + 3, 3, 2, P_CREAM);
    c_rect(frog_x + 8, fy + 10, 12, 2, P_PLUM2);

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 88, 3, P_PLUM);
        c_text_center("GAME OVER", SCREEN_W * 0.5f, 100, 28, P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), SCREEN_W * 0.5f, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 158, 8, P_PLUM2);
    }
}

const char *hopper_kit_hud(void) {
    return TextFormat("SCORE %d   LV %d   HOMES %d   TIME %d   LIVES %d",
                      score, level, homes, timer_frames / 60, lives);
}
