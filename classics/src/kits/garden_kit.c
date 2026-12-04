#include "garden_kit.h"
#include <string.h>

#define GW 6
#define GH 4
#define CELLW 56
#define CELLH 42
#define OX 20
#define OY 48

static unsigned char plot[GW][GH];
static float grow[GW][GH], pest_t;
static bool pest[GW][GH];
static int coins, harvests;
static float time_left;
static bool over, won;

static void clear_pests(void) { memset(pest, 0, sizeof pest); }

void garden_kit_init(void) {
    memset(plot, 0, sizeof plot);
    memset(grow, 0, sizeof grow);
    clear_pests();
    coins = 3; harvests = 0; time_left = 90; pest_t = 5; over = won = false;
}

static void spawn_pest(void) {
    for (int i = 0; i < 60; i++) {
        int x = core_rnd() % GW, y = core_rnd() % GH;
        if (plot[x][y] && !pest[x][y]) { pest[x][y] = true; return; }
    }
}

void garden_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm) garden_kit_init();
        return;
    }
    if (in.restart) { garden_kit_init(); return; }
    time_left -= dt;
    if (time_left <= 0) { time_left = 0; over = true; won = harvests >= 10; c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER); return; }

    pest_t -= dt;
    if (pest_t <= 0) { spawn_pest(); pest_t = 7.0f; }
    for (int x = 0; x < GW; x++) for (int y = 0; y < GH; y++) {
        if (plot[x][y] == 1 || plot[x][y] == 2) {
            if (!pest[x][y]) grow[x][y] += dt * 0.17f;
            if (grow[x][y] >= 1) { grow[x][y] = 1; plot[x][y] = 3; }
        }
    }

    if (in.mouse_left && in.mouse_gx >= OX && in.mouse_gx < OX + GW * CELLW &&
        in.mouse_gy >= OY && in.mouse_gy < OY + GH * CELLH) {
        int x = (int)(in.mouse_gx - OX) / CELLW;
        int y = (int)(in.mouse_gy - OY) / CELLH;
        if (pest[x][y]) { pest[x][y] = false; c_sfx(SFX_HIT); return; }
        if (plot[x][y] == 0) {
            if (coins > 0) { coins--; plot[x][y] = 1; grow[x][y] = 0; c_sfx(SFX_COIN); }
            else c_sfx(SFX_ERROR);
        } else if (plot[x][y] == 1 || plot[x][y] == 2) {
            grow[x][y] += 0.35f;
            plot[x][y] = 2;
            c_sfx(SFX_TICK);
        } else if (plot[x][y] == 3) {
            plot[x][y] = 0; grow[x][y] = 0; coins += 3; harvests++;
            c_sfx(SFX_SCORE);
            if (harvests >= 10) { won = true; c_sfx(SFX_LEVEL); }
        }
    }
}

void garden_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_MINT);
    for (int i = 0; i < 18; i++) c_rect(0, i * 15, SCREEN_W, 1, (Color){ 61, 47, 66, 18 });
    c_rect(OX - 8, OY - 8, GW * CELLW + 16, GH * CELLH + 16, P_SAGE);
    c_rect_lines(OX - 8, OY - 8, GW * CELLW + 16, GH * CELLH + 16, 3, P_PLUM);
    for (int x = 0; x < GW; x++) for (int y = 0; y < GH; y++) {
        float cx = OX + x * CELLW, cy = OY + y * CELLH;
        c_rect(cx + 2, cy + 2, CELLW - 4, CELLH - 4, (x + y) & 1 ? P_PEACH : (Color){ 244, 212, 185, 255 });
        c_rect(cx + 4, cy + 5, CELLW - 8, 2, (Color){ 255, 248, 238, 90 });
        if (plot[x][y]) {
            float gx = cx + CELLW * 0.5f;
            float gy = cy + CELLH - 8;
            if (plot[x][y] == 1) {
                c_circle(gx, gy - 3, 5, P_SAGE);
            } else if (plot[x][y] == 2) {
                c_rect(gx - 2, gy - 16, 4, 16, P_SAGE);
                c_circle(gx - 5, gy - 17, 5, P_MINT);
                c_circle(gx + 5, gy - 20, 5, P_MINT);
            } else {
                c_rect(gx - 2, gy - 20, 4, 20, P_SAGE);
                Color c = (x + y) & 1 ? P_ROSE : P_BUTTER;
                c_circle(gx, gy - 23, 8, c);
                c_circle(gx, gy - 23, 3, P_CREAM);
            }
            c_rect(cx + 8, cy + CELLH - 14, (CELLW - 16) * (grow[x][y] > 1 ? 1 : grow[x][y]), 3,
                   grow[x][y] > 0.9f ? P_BUTTER : P_MINT);
        }
        if (pest[x][y]) {
            c_circle(cx + CELLW - 13, cy + 13, 5, P_ROSE);
            c_rect(cx + CELLW - 16, cy + 10, 2, 2, P_PLUM);
            c_rect(cx + CELLW - 11, cy + 10, 2, 2, P_PLUM);
        }
        c_rect_lines(cx + 2, cy + 2, CELLW - 4, CELLH - 4, 1, (Color){ 61, 47, 66, 40 });
    }

    c_rect(374, 48, 92, 168, P_CREAM);
    c_rect_lines(374, 48, 92, 168, 2, P_PLUM);
    c_text_scale("COINS", 384, 58, 1, P_PLUM2);
    c_text_scale(TextFormat("%d", coins), 384, 72, 2, P_ROSE);
    c_text_scale("HARVEST", 384, 102, 1, P_PLUM2);
    c_text_scale(TextFormat("%d/10", harvests), 384, 116, 2, P_SAGE);
    c_text_scale("TIME", 384, 146, 1, P_PLUM2);
    c_text_scale(TextFormat("%d", (int)time_left), 384, 160, 2, P_PLUM);
    c_text_scale("CLICK", 384, 190, 1, P_PLUM2);

    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 84, 240, 96, P_CREAM);
        c_rect_lines(120, 84, 240, 96, 3, P_PLUM);
        c_text_center(won ? "GARDEN BLOOMS" : "GARDEN SLEEPS", 240, 100, 24,
                      won ? P_SAGE : P_ROSE);
        c_text_center(TextFormat("%d HARVESTED", harvests), 240, 138, 8, P_PLUM);
        c_text_center("R TO PLANT AGAIN", 240, 156, 8, P_PLUM2);
    }
}

const char *garden_kit_hud(void) {
    return TextFormat("TIME %d   HARVEST %d/10   COINS %d", (int)time_left, harvests, coins);
}
