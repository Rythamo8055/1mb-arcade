#include "fish_kit.h"
#include <math.h>

#define NF 9
#define BOATY 214.0f
#define WATER 66.0f

typedef struct { float x, y, vx; int kind; } Fish;
static Fish fish[NF];
static float bx, hy, time_left;
static int caught, score;
static bool over;

static void reset_fish(Fish *f) {
    f->x = 20 + (float)(core_rnd() % (SCREEN_W - 40));
    f->y = WATER + 20 + (float)(core_rnd() % 150);
    f->vx = (core_rnd() & 1 ? 1 : -1) * (14.0f + (float)(core_rnd() % 28));
    f->kind = (int)(core_rnd() % 3);
}

void fish_kit_init(void) {
    bx = 240; hy = BOATY; time_left = 60; caught = 0; score = 0; over = false;
    for (int i = 0; i < NF; i++) reset_fish(&fish[i]);
}

void fish_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm || in.action) fish_kit_init();
        return;
    }
    if (in.restart) { fish_kit_init(); return; }
    time_left -= dt;
    if (time_left <= 0) { time_left = 0; over = true; c_sfx(SFX_GAME_OVER); return; }

    bx += ((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 145.0f * dt;
    if (bx < 24) bx = 24;
    if (bx > SCREEN_W - 24) bx = SCREEN_W - 24;

    if (in.action_down) {
        if (hy < 252) hy += 120.0f * dt;
    } else {
        if (hy > BOATY) hy -= 210.0f * dt;
        if (hy < BOATY) hy = BOATY;
    }

    for (int i = 0; i < NF; i++) {
        Fish *f = &fish[i];
        f->x += f->vx * dt;
        if (f->x < 12) { f->x = 12; f->vx = -f->vx; }
        if (f->x > SCREEN_W - 12) { f->x = SCREEN_W - 12; f->vx = -f->vx; }
        if (hy > BOATY + 3 && fabsf(f->x - bx) < 15 && fabsf(f->y - hy) < 13) {
            score += 8 + (int)((hy - WATER) / 16) + f->kind * 4;
            caught++;
            c_sfx(SFX_COIN);
            reset_fish(f);
            hy = BOATY;
        }
    }
}

void fish_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 155, 207, 207, 255 });
    c_rect(0, 0, SCREEN_W, WATER, P_SKY);
    c_circle(412, 28, 18, P_BUTTER);
    c_rect(40, 26, 62, 7, P_CREAM);
    c_rect(52, 18, 34, 7, P_CREAM);
    for (int i = 0; i < 24; i++) {
        float y = WATER + i * 8;
        c_rect(0, y, SCREEN_W, 9, i & 1 ? (Color){ 155, 207, 207, 255 } : P_SKY);
    }
    for (int i = 0; i < 5; i++) {
        float x = 42 + i * 98;
        c_circle(x, WATER + 9, 8, P_MINT);
        c_circle(x + 5, WATER + 7, 5, P_MINT);
    }
    for (int i = 0; i < 14; i++) {
        float x = (i * 71) % SCREEN_W;
        float y = WATER + 20 + (i * 47) % 170;
        c_circle(x, y, 2, (Color){ 255, 248, 238, 120 });
    }
    for (int i = 0; i < NF; i++) {
        Fish *f = &fish[i];
        Color c = f->kind == 0 ? P_ROSE : f->kind == 1 ? P_BUTTER : P_PEACH;
        c_circle(f->x, f->y, 7, c);
        DrawTriangle((Vector2){ f->x + (f->vx > 0 ? -9 : 9), f->y },
                     (Vector2){ f->x + (f->vx > 0 ? -2 : 2), f->y - 6 },
                     (Vector2){ f->x + (f->vx > 0 ? -2 : 2), f->y + 6 }, c);
        c_circle(f->x + (f->vx > 0 ? 3 : -3), f->y - 1, 1.5f, P_PLUM);
    }
    c_line(bx, BOATY, bx, hy, P_CREAM);
    c_circle(bx, hy, 4, P_CREAM);
    c_rect(bx - 20, BOATY - 8, 40, 10, P_PEACH);
    c_rect(bx - 14, BOATY - 22, 3, 14, P_PLUM2);
    c_rect(bx - 12, BOATY - 21, 14, 10, P_CREAM);
    c_text_center(TextFormat("%d", (int)time_left), 38, 8, 16, P_PLUM);
    c_text_center(TextFormat("CATCH %d", caught), 240, 8, 12, P_PLUM);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 84, 240, 96, P_CREAM);
        c_rect_lines(120, 84, 240, 96, 3, P_PLUM);
        c_text_center("POND CLOSED", 240, 100, 24, P_ROSE);
        c_text_center(TextFormat("%d FISH  %d POINTS", caught, score), 240, 138, 8, P_PLUM);
        c_text_center("R TO FISH AGAIN", 240, 156, 8, P_PLUM2);
    }
}

const char *fish_kit_hud(void) {
    return TextFormat("TIME %d   CATCH %d   SCORE %d", (int)time_left, caught, score);
}
