#include "cafe_kit.h"
#include <string.h>

typedef struct {
    bool active;
    int order[3], n;
    float patience, maxp;
    int kind;
} Customer;

static Customer cust[3];
static int selected, tray[4], ntray, hearts, score, combo, served;
static float time_left, spawn_t;
static bool over, won;

static void make_customer(Customer *c, int slot) {
    c->active = true;
    c->n = 2 + ((score + slot) % 2);
    for (int i = 0; i < c->n; i++) c->order[i] = (int)(core_rnd() % 3);
    c->maxp = 18.0f + (float)(core_rnd() % 8);
    c->patience = c->maxp;
    c->kind = slot;
}

void cafe_kit_init(void) {
    memset(cust, 0, sizeof cust);
    memset(tray, 0, sizeof tray);
    selected = 0; ntray = 0; hearts = 3; score = 0; combo = 0; served = 0;
    time_left = 80; spawn_t = 1.5f; over = won = false;
    make_customer(&cust[0], 0);
    make_customer(&cust[1], 1);
}

static void lose_customer(int i) {
    cust[i].active = false;
    combo = 0;
}

static void serve(void) {
    Customer *c = &cust[selected];
    if (!c->active) { c_sfx(SFX_ERROR); return; }
    bool ok = ntray == c->n;
    for (int i = 0; ok && i < c->n; i++) if (tray[i] != c->order[i]) ok = false;
    if (ok) {
        score += 20 + combo * 5;
        combo++;
        served++;
        c_sfx(SFX_SCORE);
        c->active = false;
        ntray = 0;
        spawn_t = 1.4f;
    } else {
        hearts--;
        combo = 0;
        ntray = 0;
        c_sfx(SFX_ERROR);
        if (hearts <= 0) { over = true; c_sfx(SFX_GAME_OVER); }
    }
}

void cafe_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm) cafe_kit_init();
        return;
    }
    if (in.restart) { cafe_kit_init(); return; }
    time_left -= dt;
    if (time_left <= 0) { time_left = 0; over = true; won = served >= 10; c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER); return; }

    if (in.left_pressed) selected = (selected + 2) % 3;
    if (in.right_pressed) selected = (selected + 1) % 3;
    if (in.one) { if (ntray < 4) tray[ntray++] = 0; c_sfx(SFX_TICK); }
    if (in.two) { if (ntray < 4) tray[ntray++] = 1; c_sfx(SFX_TICK); }
    if (in.three) { if (ntray < 4) tray[ntray++] = 2; c_sfx(SFX_TICK); }
    if (in.zero) { ntray = 0; c_sfx(SFX_TICK); }
    if (in.confirm || in.action) serve();

    for (int i = 0; i < 3; i++) if (cust[i].active) {
        cust[i].patience -= dt;
        if (cust[i].patience <= 0) {
            lose_customer(i);
            hearts--;
            c_sfx(SFX_GAME_OVER);
            if (hearts <= 0) over = true;
        }
    }

    spawn_t -= dt;
    if (spawn_t <= 0) {
        for (int i = 0; i < 3; i++) if (!cust[i].active) {
            make_customer(&cust[i], i);
            break;
        }
        spawn_t = 5.0f;
    }
}

static void draw_item(float x, float y, int item, float s) {
    if (item == 0) {
        c_rect(x, y, 10 * s, 10 * s, P_CREAM);
        c_rect(x + 1, y + 1, 8 * s, 4 * s, P_PLUM2);
        c_rect(x + 10 * s, y + 3 * s, 2 * s, 4 * s, P_CREAM);
    } else if (item == 1) {
        c_rect(x, y, 10 * s, 10 * s, P_MINT);
        c_rect(x + 1, y + 1, 8 * s, 4 * s, P_SAGE);
        c_rect(x + 10 * s, y + 3 * s, 2 * s, 4 * s, P_MINT);
    } else {
        DrawTriangle((Vector2){ x, y + 10 * s }, (Vector2){ x + 10 * s, y + 10 * s },
                     (Vector2){ x + 5 * s, y }, P_PEACH);
        c_rect(x + 3 * s, y + 7 * s, 4 * s, 2 * s, P_CREAM);
    }
}

void cafe_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_CREAM2);
    c_rect(0, 0, SCREEN_W, 100, P_LAVENDER);
    for (int i = 0; i < 8; i++) c_rect(i * 60, 0, 30, 100, (Color){ 190, 174, 221, 70 });
    c_rect(0, 120, SCREEN_W, 8, P_PEACH);
    c_rect(0, 128, SCREEN_W, 50, P_CREAM);

    for (int i = 0; i < 3; i++) {
        Customer *c = &cust[i];
        float x = 70 + i * 170;
        if (!c->active) continue;
        c_circle(x, 112, 16, i == selected ? P_BUTTER : P_PEACH);
        c_circle(x, 108, 10, i == selected ? P_CREAM : P_CREAM2);
        c_rect(x - 5, 104, 2, 2, P_PLUM);
        c_rect(x + 3, 104, 2, 2, P_PLUM);
        c_rect(x - 3, 110, 6, 1, P_PLUM2);
        c_rect(x - 34, 22, 68, 38, P_CREAM);
        c_rect_lines(x - 34, 22, 68, 38, 2, i == selected ? P_ROSE : P_PLUM2);
        for (int k = 0; k < c->n; k++) draw_item(x - 28 + k * 19, 30, c->order[k], 1.4f);
        c_rect(x - 34, 64, 68, 5, P_PLUM2);
        c_rect(x - 34, 64, 68 * (c->patience / c->maxp), 5, c->patience < 5 ? P_ROSE : P_MINT);
    }

    c_text_scale("TRAY", 18, 184, 1, P_PLUM2);
    for (int i = 0; i < 4; i++) {
        c_rect(60 + i * 46, 176, 38, 34, i < ntray ? P_CREAM : P_LAVENDER);
        c_rect_lines(60 + i * 46, 176, 38, 34, 1, P_PLUM2);
        if (i < ntray) draw_item(74 + i * 46, 184, tray[i], 1.8f);
    }
    c_text_scale("1 COFFEE   2 TEA   3 CAKE   0 CLEAR", 20, 222, 1, P_PLUM2);
    c_text_scale("LEFT/RIGHT PICK   ENTER SERVE", 20, 238, 1, P_PLUM2);
    c_text_center(TextFormat("HEARTS %d   SCORE %d   TIME %d", hearts, score, (int)time_left),
                  240, 252, 8, P_PLUM);

    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 82, 240, 100, P_CREAM);
        c_rect_lines(120, 82, 240, 100, 3, P_PLUM);
        c_text_center(won ? "CAFE CLOSED HAPPY" : "CAFE CLOSED", 240, 98, 24,
                      won ? P_SAGE : P_ROSE);
        c_text_center(TextFormat("SERVED %d   SCORE %d", served, score), 240, 138, 8, P_PLUM);
        c_text_center("R TO OPEN AGAIN", 240, 156, 8, P_PLUM2);
    }
}

const char *cafe_kit_hud(void) {
    return TextFormat("HEARTS %d   SCORE %d   TIME %d", hearts, score, (int)time_left);
}
