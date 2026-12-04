#include "lum_kit.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define WORLD_W 1720.0f
#define PW 14.0f
#define PH 20.0f
#define GRAV 760.0f
#define JUMPV 330.0f

typedef struct { float x, y, w, h, life; bool dyn; } Plat;
typedef struct { float x, y; bool lit; } Torch;
typedef struct { float x, y, base, amp, phase; bool alive; } Moth;

static Plat plats[44];
static int nplat;
static Torch torches[4];
static Moth moths[5];
static int nmoth;

static float px, py, vx, vy, wax, camx, invuln, msg_t, start_t, anim, drip_cd, flash;
static int on_ground, face, lit_count, cp_x, cp_y, over, won;
static char msg[72];
static const char *torch_lines[4] = {
    "Keep the flame. Don't spend yourself.",
    "The others left a trail. Use it.",
    "You don't have to carry it alone.",
    "One more step. Then rest."
};

static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static bool torches_lit_all(void) { return lit_count >= 4; }
static bool hit(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}
static void say(const char *s, float t) { snprintf(msg, sizeof msg, "%s", s); msg_t = t; }

static void add_plat(float x, float y, float w, float h, bool dyn) {
    if (nplat >= 44) return;
    plats[nplat++] = (Plat){ x, y, w, h, dyn ? 9.0f : 0.0f, dyn };
}

static void build_level(void) {
    nplat = 0; nmoth = 0; lit_count = 0;
    px = 40; py = 208; vx = vy = 0; face = 1;
    wax = 100; camx = 0; invuln = 0; msg_t = 0; start_t = 2.8f;
    anim = 0; drip_cd = 0; flash = 0; over = won = 0;
    cp_x = 40; cp_y = 210;
    memset(plats, 0, sizeof plats);
    memset(torches, 0, sizeof torches);
    memset(moths, 0, sizeof moths);
    msg[0] = 0;

    add_plat(0, 238, 150, 24, false);
    add_plat(230, 238, 170, 24, false);
    add_plat(480, 238, 140, 24, false);
    add_plat(700, 238, 120, 24, false);
    add_plat(910, 238, 150, 24, false);
    add_plat(1150, 238, 160, 24, false);
    add_plat(1400, 238, 180, 24, false);
    add_plat(1660, 238, 60, 24, false);

    add_plat(260, 195, 70, 10, false);
    add_plat(390, 170, 70, 10, false);
    add_plat(520, 185, 80, 10, false);
    add_plat(640, 150, 70, 10, false);
    add_plat(780, 185, 70, 10, false);
    add_plat(860, 140, 60, 10, false);
    add_plat(980, 170, 80, 10, false);
    add_plat(1080, 130, 70, 10, false);
    add_plat(1200, 175, 80, 10, false);
    add_plat(1280, 135, 60, 10, false);
    add_plat(1380, 180, 80, 10, false);
    add_plat(1450, 140, 60, 10, false);
    add_plat(1540, 185, 80, 10, false);

    torches[0] = (Torch){ 330, 214, false };
    torches[1] = (Torch){ 540, 214, false };
    torches[2] = (Torch){ 1040, 214, false };
    torches[3] = (Torch){ 1480, 214, false };

    moths[0] = (Moth){ 600, 130, 130, 28, 0, true };
    moths[1] = (Moth){ 930, 105, 105, 24, 1.7f, true };
    moths[2] = (Moth){ 1320, 120, 120, 30, 3.1f, true };
    moths[3] = (Moth){ 1600, 100, 100, 20, 4.4f, true };
    nmoth = 4;
}

void lum_kit_init(void) { build_level(); }

static bool solid(float x, float y, float w, float h) {
    if (y + h > 270) return false;
    for (int i = 0; i < nplat; i++) if (hit(x, y, w, h, plats[i].x, plats[i].y, plats[i].w, plats[i].h))
        return true;
    return false;
}

static void respawn(void) {
    px = cp_x; py = cp_y; vx = vy = 0; on_ground = false;
    invuln = 1.2f;
    wax -= 18;
    if (wax <= 0) {
        wax = 0; over = 1; c_sfx(SFX_GAME_OVER);
    } else {
        say("THE DARK IS COLD", 1.6f);
        c_sfx(SFX_HIT);
    }
}

void lum_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) lum_kit_init();
        return;
    }
    if (in.restart) { lum_kit_init(); return; }
    if (start_t > 0) {
        start_t -= dt;
        if (in.action || in.confirm) start_t = 0;
        if (start_t <= 0) say("DOWN DRIPS A STEP", 2.0f);
        return;
    }
    anim += dt;
    if (msg_t > 0) msg_t -= dt;
    if (invuln > 0) invuln -= dt;
    if (drip_cd > 0) drip_cd -= dt;
    if (flash > 0) flash -= dt;

    for (int i = 0; i < nplat; i++) if (plats[i].dyn) {
        plats[i].life -= dt;
        if (plats[i].life <= 0) {
            for (int j = i; j < nplat - 1; j++) plats[j] = plats[j + 1];
            nplat--; i--;
        }
    }

    int ax = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    if (ax) face = ax;
    float target = ax * 112.0f;
    vx += (target - vx) * 13.0f * dt;
    if (fabsf(vx) < 2 && !ax) vx = 0;

    if ((in.up_pressed || in.action) && on_ground) {
        if (wax >= 5) {
            wax -= 5;
            vy = -JUMPV;
            on_ground = false;
            c_sfx(SFX_TICK);
        } else {
            say("TOO LOW TO JUMP", 1.0f);
        }
    }

    if (in.down_pressed && drip_cd <= 0) {
        if (wax >= 15) {
            wax -= 15;
            float dy = on_ground ? py + PH - 2 : py + PH + 4;
            add_plat(px + face * 20 - 22, dy, 44, 8, true);
            drip_cd = 0.32f;
            c_sfx(SFX_MOVE);
            if (lit_count == 0) say("WAX MAKES A STEP", 1.1f);
        } else {
            say("NOT ENOUGH WAX", 1.0f);
        }
    }

    vy += GRAV * dt;
    if (vy > 460) vy = 460;

    float nx = px + vx * dt;
    if (!solid(nx, py, PW, PH)) px = nx; else vx = 0;
    float ny = py + vy * dt;
    bool ground = false;
    if (vy >= 0) {
        float top = 1e9f;
        for (int i = 0; i < nplat; i++) {
            Plat *p = &plats[i];
            if (px + PW > p->x + 0.1f && px < p->x + p->w - 0.1f &&
                py + PH <= p->y + 3.0f && ny + PH >= p->y && p->y < top) top = p->y;
        }
        if (top < 1e8f) { py = top - PH; vy = 0; ground = true; }
        else py = ny;
    } else {
        float bot = -1e9f;
        for (int i = 0; i < nplat; i++) {
            Plat *p = &plats[i];
            if (px + PW > p->x + 0.1f && px < p->x + p->w - 0.1f &&
                py >= p->y + p->h - 3.0f && ny <= p->y + p->h && p->y + p->h > bot)
                bot = p->y + p->h;
        }
        if (bot > -1e8f) { py = bot; vy = 0; }
        else py = ny;
    }
    on_ground = ground;

    if (py > 258) { respawn(); if (over) return; }

    for (int i = 0; i < 4; i++) if (!torches[i].lit) {
        if (fabsf(px + PW * 0.5f - torches[i].x) < 30 && fabsf(py + PH - torches[i].y) < 42) {
            torches[i].lit = true;
            lit_count++;
            wax = clampf(wax + 34, 0, 100);
            cp_x = torches[i].x - 34;
            cp_y = 210;
            flash = 0.25f;
            say(torch_lines[i], 2.4f);
            c_sfx(SFX_LEVEL);
        }
    }

    for (int i = 0; i < nmoth; i++) if (moths[i].alive) {
        Moth *m = &moths[i];
        float mx = m->base + sinf(anim * 1.4f + m->phase) * 42;
        float my = m->y + sinf(anim * 2.3f + m->phase) * m->amp;
        if (invuln <= 0 && fabsf(px + PW * 0.5f - mx) < 18 && fabsf(py + PH * 0.5f - my) < 18) {
            wax -= 14;
            invuln = 1.1f;
            vx = (px + PW * 0.5f < mx ? -1 : 1) * 60;
            c_shake(3); c_sfx(SFX_HIT);
            say("MOTH TOOK A BITE", 1.1f);
            if (wax <= 0) { wax = 0; over = 1; c_sfx(SFX_GAME_OVER); }
        }
    }

    if (px > 1630 && torches_lit_all()) {
        won = 1;
        c_sfx(SFX_LEVEL);
    } else if (px > 1630) {
        say("THE BEACON NEEDS FOUR FLAMES", 1.4f);
    }

    camx = clampf(px - 180, 0, WORLD_W - 480);
}

static void draw_torch(Torch *t, int i) {
    float x = t->x - camx, y = t->y;
    c_rect(x - 2, y, 4, 30, P_PLUM2);
    c_rect(x - 6, y + 28, 12, 4, P_PLUM);
    if (t->lit) {
        float f = 10 + sinf(anim * 9 + i) * 3;
        c_circle(x, y - 4, f, P_BUTTER);
        c_circle(x, y - 8, f * 0.6f, P_CREAM);
        c_circle(x, y - 2, f * 0.35f, P_ROSE);
    } else {
        c_circle(x, y, 4, P_PLUM2);
    }
}

void lum_kit_draw(void) {
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, (Color){ 22, 18, 30, 255 }, (Color){ 42, 32, 46, 255 });
    // Lighthouse wall ribs and far windows.
    for (int i = 0; i < 9; i++) {
        float x = i * 220 - camx * 0.2f;
        c_rect(x, 0, 10, 270, (Color){ 30, 26, 38, 255 });
        for (int j = 0; j < 3; j++) c_circle(x + 5, 40 + j * 70, 4, (Color){ 60, 52, 60, 255 });
    }
    for (int i = 0; i < 6; i++) {
        float x = i * 300 - camx * 0.35f;
        c_rect(x, 30, 26, 80, (Color){ 34, 30, 42, 255 });
        c_rect_lines(x, 30, 26, 80, 1, (Color){ 70, 58, 72, 255 });
    }

    for (int i = 0; i < nplat; i++) {
        Plat *p = &plats[i];
        float x = p->x - camx;
        if (x > SCREEN_W || x + p->w < 0) continue;
        if (p->dyn) {
            c_rect(x, p->y, p->w, p->h, P_BUTTER);
            c_rect(x + 2, p->y, p->w - 4, 2, P_CREAM);
            c_rect_lines(x, p->y, p->w, p->h, 1, P_ROSE);
            c_circle(x + 8, p->y + 8, 3, P_ROSE);
            c_circle(x + p->w - 8, p->y + 8, 2, P_ROSE);
        } else {
            c_rect(x, p->y, p->w, p->h, P_PLUM2);
            c_rect(x, p->y, p->w, 3, (Color){ 118, 92, 92, 255 });
            c_rect_lines(x, p->y, p->w, p->h, 1, P_PLUM);
        }
    }

    for (int i = 0; i < 4; i++) draw_torch(&torches[i], i);

    // Beacon.
    float bx = 1660 - camx;
    c_rect(bx, 180, 60, 58, P_PLUM2);
    c_rect_lines(bx, 180, 60, 58, 2, P_BUTTER);
    for (int i = 0; i < 4; i++) c_circle(bx + 12 + i * 12, 204, 5, torches[i].lit ? P_BUTTER : P_PLUM);
    c_text_center_scale("BEACON", bx + 30, 222, 1, P_CREAM);

    for (int i = 0; i < nmoth; i++) if (moths[i].alive) {
        float mx = moths[i].base + sinf(anim * 1.4f + moths[i].phase) * 42 - camx;
        float my = moths[i].y + sinf(anim * 2.3f + moths[i].phase) * moths[i].amp;
        Color c = (Color){ 92, 78, 92, 255 };
        c_circle(mx - 5, my - 3, 5, c);
        c_circle(mx + 5, my - 3, 5, c);
        c_circle(mx, my, 2, P_ROSE);
    }

    float x = px - camx;
    if (invuln > 0 && ((int)(anim * 14) & 1)) { /* blink */ }
    else {
        c_rect(x + 2, py + 2, PW - 4, PH - 2, P_CREAM);
        c_rect(x + 2, py + PH - 5, PW - 4, 5, P_PEACH);
        c_rect(x + 2, py + PH - 2, 4, 3, P_ROSE);
        c_rect(x + PW - 6, py + PH - 3, 4, 4, P_ROSE);
        c_circle(x + PW * 0.5f, py - 2, 3.5f, P_CREAM);
        float fl = 7 + sinf(anim * 13) * 2.5f + wax * 0.035f;
        c_circle(x + PW * 0.5f, py - 12, fl, P_BUTTER);
        c_circle(x + PW * 0.5f, py - 15, fl * 0.55f, P_CREAM);
        c_circle(x + PW * 0.5f, py - 9, fl * 0.3f, P_ROSE);
        c_rect(x + 4, py + 6, 2, 2, P_PLUM);
        c_rect(x + 9, py + 6, 2, 2, P_PLUM);
        c_rect(x + 6, py + 11, 4, 1, P_PLUM2);
    }
    if (flash > 0) c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 255, 238, 180, (unsigned char)(flash * 180) });

    // Darkness and light pools.
    int dark = 115 - (int)(wax * 0.10f);
    if (dark < 80) dark = 80;
    if (dark > 115) dark = 115;
    c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 6, 14, (unsigned char)dark });
    float r = 30 + wax * 0.8f;
    c_circle(x + PW * 0.5f, py + PH * 0.5f, r, (Color){ 255, 226, 150, 28 });
    c_circle(x + PW * 0.5f, py + PH * 0.5f, r * 0.6f, (Color){ 255, 226, 150, 20 });
    for (int i = 0; i < 4; i++) if (torches[i].lit) {
        c_circle(torches[i].x - camx, torches[i].y - 4, 60, (Color){ 255, 210, 130, 18 });
    }

    // HUD.
    c_rect(0, 0, SCREEN_W, 30, (Color){ 30, 24, 34, 238 });
    c_rect(0, 30, SCREEN_W, 2, P_BUTTER);
    c_text_scale("LUM", 6, 3, 2, P_CREAM);
    c_text_scale("THE LAST CANDLE", 6, 21, 1, P_BUTTER);
    c_rect(150, 9, 130, 9, (Color){ 46, 36, 44, 255 });
    c_rect(150, 9, 130 * wax / 100.0f, 9, wax > 30 ? P_BUTTER : P_ROSE);
    c_rect_lines(150, 9, 130, 9, 1, P_PLUM2);
    c_text_scale(TextFormat("WAX %d", (int)wax), 288, 10, 1, P_CREAM);
    for (int i = 0; i < 4; i++) c_circle(378 + i * 14, 13, 5, torches[i].lit ? P_BUTTER : P_PLUM2);
    c_text_scale("TORCHES", 374, 22, 1, P_PLUM2);

    if (msg_t > 0) {
        c_rect(90, 42, 300, 24, (Color){ 20, 16, 24, 220 });
        c_rect_lines(90, 42, 300, 24, 1, P_BUTTER);
        c_text_center(msg, 240, 50, 8, P_CREAM);
    }
    if (start_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 12, 8, 14, 245 });
        c_text_center("LUM", 240, 78, 48, P_BUTTER);
        c_text_center("THE LAST CANDLE", 240, 126, 12, P_CREAM);
        c_text_center("The beacon must burn before the ship passes.", 240, 154, 8, P_PLUM2);
        c_text_center("SPACE BEGIN", 240, 196, 8, P_ROSE);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 10, 8, 12, 230 });
        c_rect(90, 68, 300, 132, P_CREAM);
        c_rect_lines(90, 68, 300, 132, 3, P_PLUM);
        c_text_center(won ? "THE SHIP SAW THE LIGHT" : "THE FLAME WENT OUT", 240, 84, 12,
                      won ? P_SAGE : P_ROSE);
        c_text_center(won ? "Lum slept, warm, beside the beacon." : "The dark kept the rest.",
                      240, 112, 8, P_PLUM);
        c_text_center(TextFormat("TORCHES %d/4  WAX %d", lit_count, (int)wax), 240, 136, 8, P_PLUM2);
        c_text_center("R TO RELIGHT", 240, 168, 8, P_PLUM2);
    }
}

const char *lum_kit_hud(void) {
    return TextFormat("LUM   WAX %d   TORCHES %d/4", (int)wax, lit_count);
}
