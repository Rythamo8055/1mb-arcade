#include "bounce_kit.h"
#include <math.h>

#define NP 40
#define PW 14
#define PH 16

typedef struct { float x, y, w; int kind; } Plat;
static Plat plats[NP];
static float px, py, vx, vy, cam, top_y, max_h;
static int score, best;
static bool over;

static void make_plat(int i, float y) {
    plats[i].y = y;
    plats[i].w = 48 + (float)(core_rnd() % 44);
    plats[i].x = 18 + (float)(core_rnd() % (SCREEN_W - 36 - (int)plats[i].w));
    plats[i].kind = (int)(core_rnd() % 3);
}

void bounce_kit_init(void) {
    px = 232; py = 210; vx = vy = 0; cam = 0; score = 0; over = false;
    max_h = 0; top_y = 252;
    for (int i = 0; i < NP; i++) {
        make_plat(i, top_y);
        top_y -= 38 + (float)(core_rnd() % 28);
    }
}

void bounce_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm || in.action) bounce_kit_init();
        return;
    }
    if (in.restart) { bounce_kit_init(); return; }

    vx += ((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 800.0f * dt;
    vx *= (in.left || in.right) ? 0.94f : 0.86f;
    if (vx > 180) vx = 180;
    if (vx < -180) vx = -180;
    px += vx * dt;
    if (px < 0) px = SCREEN_W - PW;
    if (px > SCREEN_W - PW) px = 0;

    float old_bottom = py + PH;
    vy += 900.0f * dt;
    if (vy > 420) vy = 420;
    py += vy * dt;

    if (vy > 0) {
        for (int i = 0; i < NP; i++) {
            Plat *p = &plats[i];
            if (px + PW < p->x || px > p->x + p->w) continue;
            if (old_bottom <= p->y + 3 && py + PH >= p->y && py + PH < p->y + 24) {
                py = p->y - PH;
                vy = -310;
                c_sfx(SFX_TICK);
                break;
            }
        }
    }

    if (py < cam + 95) cam = py - 95;
    float height = -cam;
    if (height > max_h) max_h = height;
    score = (int)(max_h / 10);

    for (int i = 0; i < NP; i++) if (plats[i].y > cam + 330) {
        make_plat(i, top_y);
        top_y -= 38 + (float)(core_rnd() % 28);
    }
    if (py - cam > 290) {
        over = true;
        if (score > best) best = score;
        c_sfx(SFX_GAME_OVER);
    }
}

void bounce_kit_draw(void) {
    for (int i = 0; i < 18; i++) {
        float k = (float)i / 18.0f;
        Color a = P_SKY, b = P_LAVENDER;
        c_rect(0, i * 15, SCREEN_W, 16,
               (Color){ (unsigned char)(a.r + (b.r - a.r) * k),
                        (unsigned char)(a.g + (b.g - a.g) * k),
                        (unsigned char)(a.b + (b.b - a.b) * k), 255 });
    }
    c_circle(402, 36, 20, P_BUTTER);
    c_circle(394, 30, 7, (Color){ 255, 235, 185, 255 });
    for (int i = 0; i < 4; i++) {
        float x = 40 + i * 120 + sinf(GetTime() * 0.3f + i) * 8;
        c_rect(x, 56 + (i % 2) * 24, 42, 7, P_CREAM);
        c_rect(x + 10, 50 + (i % 2) * 24, 24, 7, P_CREAM);
    }
    for (int i = 0; i < NP; i++) {
        float y = plats[i].y - cam;
        if (y < -20 || y > SCREEN_H + 20) continue;
        Color c = plats[i].kind == 0 ? P_MINT : plats[i].kind == 1 ? P_PEACH : P_CREAM;
        c_rect(plats[i].x, y, plats[i].w, 10, c);
        c_rect(plats[i].x, y, plats[i].w, 3, P_CREAM);
        c_rect_lines(plats[i].x, y, plats[i].w, 10, 1, P_PLUM2);
    }
    float sy = py - cam;
    c_circle(px + 7, sy + 17, 7, (Color){ 61, 47, 66, 45 });
    c_rect(px, sy + 2, PW, PH - 2, P_SAGE);
    c_rect(px + 2, sy, PW - 4, 3, P_MINT);
    c_rect(px + 3, sy + 5, 2, 2, P_CREAM);
    c_rect(px + 9, sy + 5, 2, 2, P_CREAM);
    c_rect(px + 5, sy + 11, 4, 2, P_ROSE);
    c_text_center(TextFormat("%d", score), 240, 8, 24, P_PLUM);
    c_text_center("BOUNCE UP", 240, 32, 8, P_PLUM2);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 86, 240, 92, P_CREAM);
        c_rect_lines(120, 86, 240, 92, 3, P_PLUM);
        c_text_center("FELL OUT", 240, 102, 24, P_ROSE);
        c_text_center(TextFormat("HEIGHT %d", score), 240, 142, 12, P_PLUM);
        c_text_center("R TO BOUNCE AGAIN", 240, 158, 8, P_PLUM2);
    }
}

const char *bounce_kit_hud(void) {
    return TextFormat("HEIGHT %d   BEST %d", score, best);
}
