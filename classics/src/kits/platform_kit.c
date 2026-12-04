#include "platform_kit.h"
#include <math.h>

#define PW 12.0f
#define PH 16.0f
#define GRAV 750.0f
#define JUMP 290.0f
#define RUN 115.0f

typedef struct { float x, y, w, h; } R;
typedef struct { float x, y, minx, maxx; } F;
typedef struct { float x, y, minx, maxx; unsigned char dir; bool alive; } Foe;
typedef struct { float x, y; bool taken; } Coin;
typedef struct {
    const R *p; int np;
    const R *c; int nc;
    R door;
    float sx, sy;
    const F *f; int nf;
    int sky;
} Level;

static R gen_p[8];
static F gen_f[3];
static Level cur;
static unsigned hr;

static unsigned hnext(void) {
    hr = hr * 1664525u + 1013904223u;
    return hr >> 8;
}

static Foe foes[3];
static int nfoes;
static Coin coins[8];
static int ncoins, got;
static int level, lives;
static float px, py, vx, vy, coyote, jumpbuf, invuln, door_msg, squash;
static bool on_ground, won, over;

static Color mix(Color a, Color b, float t) {
    return (Color){ (unsigned char)(a.r + (b.r - a.r) * t),
                    (unsigned char)(a.g + (b.g - a.g) * t),
                    (unsigned char)(a.b + (b.b - a.b) * t), 255 };
}

static bool hit(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

static bool solid(float x, float y) {
    const Level *l = &cur;
    for (int i = 0; i < l->np; i++) {
        const R *p = &l->p[i];
        if (hit(x, y, PW, PH, p->x, p->y, p->w, p->h)) return true;
    }
    return false;
}

static void load_level(int n) {
    level = n;
    cur.p = gen_p;
    cur.c = gen_p;
    cur.nc = 0;
    cur.f = gen_f;
    cur.door = (R){ 446, 212, 24, 36 };
    cur.sx = 24;
    cur.sy = 220;
    cur.sky = (n * 3 + 1) % 5;
    hr = 0x9e3779b9u ^ ((unsigned)(n + 1) * 0x85ebca6bu);

    cur.np = 0;
    gen_p[cur.np++] = (R){ 0, 248, 150, 22 };   // ground: start
    gen_p[cur.np++] = (R){ 190, 248, 130, 22 }; // ground: middle
    gen_p[cur.np++] = (R){ 360, 248, 120, 22 }; // ground: door side
    for (int i = 0; i < 4; i++) {
        float w = 64.0f - (float)(hnext() % 10);
        float x = 50.0f + i * 100.0f + (float)(hnext() % 8);
        float y = 196.0f - i * 30.0f - (float)(hnext() % 4);
        gen_p[cur.np++] = (R){ x, y, w, 12 };
    }

    got = 0;
    ncoins = 0;
    coins[ncoins++] = (Coin){ 60, 226, false };  // ground coins first
    coins[ncoins++] = (Coin){ 230, 226, false };
    coins[ncoins++] = (Coin){ 400, 226, false };
    for (int i = 0; i < 4; i++) {
        const R *q = &gen_p[3 + i];
        coins[ncoins++] = (Coin){ q->x + q->w * 0.5f - 5, q->y - 16, false };
    }

    nfoes = 1 + (int)(n % 3);
    for (int i = 0; i < nfoes; i++) {
        float minx = (i & 1) ? 360.0f : 200.0f;
        float maxx = (i & 1) ? 470.0f : 310.0f;
        float x = minx + 10.0f + (float)(hnext() % (unsigned)(maxx - minx - 20));
        gen_f[i] = (F){ x, 232, minx, maxx };
    }
    cur.nf = nfoes;

    px = cur.sx; py = cur.sy;
    vx = vy = 0;
    on_ground = false;
    coyote = jumpbuf = 0;
    invuln = 0.8f;
    door_msg = 0;
    won = over = false;
    squash = 0;
}

void platform_kit_init(void) {
    lives = 3;
    load_level(0);
}

static void hurt(void) {
    if (invuln > 0 || won || over) return;
    lives--;
    c_sfx(SFX_HIT);
    if (lives <= 0) {
        over = true;
        c_sfx(SFX_GAME_OVER);
    } else {
        load_level(level);
    }
}

static void finish_level(void) {
    won = true;
    c_sfx(SFX_LEVEL);
}

void platform_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm || in.action) {
            lives = 3;
            load_level(0);
        }
        return;
    }
    if (won) {
        if (in.confirm || in.action || in.restart) load_level(level + 1);
        return;
    }

    if (in.restart) { load_level(level); return; }
    if (invuln > 0) invuln -= dt;
    if (door_msg > 0) door_msg -= dt;
    if (squash > 0) squash -= dt;

    if (in.up_pressed || in.action) jumpbuf = 0.12f;
    if (jumpbuf > 0) jumpbuf -= dt;
    if (on_ground) coyote = 0.1f;
    else if (coyote > 0) coyote -= dt;

    bool was_ground = on_ground;
    int ax = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    if (ax) {
        vx += ax * 900.0f * dt;
        if (vx > RUN) vx = RUN;
        if (vx < -RUN) vx = -RUN;
    } else {
        float fr = on_ground ? 0.78f : 0.96f;
        vx *= fr;
        if (vx > -4 && vx < 4) vx = 0;
    }

    if (jumpbuf > 0 && coyote > 0) {
        vy = -JUMP;
        on_ground = false;
        coyote = 0;
        jumpbuf = 0;
        c_sfx(SFX_TICK);
    }

    vy += GRAV * dt;
    if (vy > 420) vy = 420;

    float nx = px + vx * dt;
    if (!solid(nx, py)) px = nx;
    else vx = 0;

    float ny = py + vy * dt;
    on_ground = false;
    if (vy >= 0) {
        float top = 1e9f;
        const Level *l = &cur;
        for (int i = 0; i < l->np; i++) {
            const R *p = &l->p[i];
            if (px + PW > p->x + 0.1f && px < p->x + p->w - 0.1f &&
                py + PH <= p->y + 2.5f && ny + PH >= p->y && p->y < top) top = p->y;
        }
        if (top < 1e8f) {
            py = top - PH;
            vy = 0;
            on_ground = true;
            if (!was_ground) squash = 0.12f;
        } else py = ny;
    } else {
        float bot = -1e9f;
        const Level *l = &cur;
        for (int i = 0; i < l->np; i++) {
            const R *p = &l->p[i];
            if (px + PW > p->x + 0.1f && px < p->x + p->w - 0.1f &&
                py >= p->y + p->h - 2.5f && ny <= p->y + p->h && p->y + p->h > bot)
                bot = p->y + p->h;
        }
        if (bot > -1e8f) { py = bot; vy = 0; }
        else py = ny;
    }

    if (py > 290) { hurt(); if (over) return; }

    for (int i = 0; i < ncoins; i++) if (!coins[i].taken) {
        if (hit(px, py, PW, PH, coins[i].x - 3, coins[i].y - 3, 16, 16)) {
            coins[i].taken = true;
            got++;
            c_sfx(SFX_COIN);
        }
    }

    const Level *l = &cur;
    for (int i = 0; i < nfoes; i++) if (foes[i].alive) {
        Foe *f = &foes[i];
        f->x += f->dir * (26.0f + fminf(level * 1.5f, 26.0f)) * dt;
        if (f->x < f->minx) { f->x = f->minx; f->dir = 1; }
        if (f->x + 12 > f->maxx) { f->x = f->maxx - 12; f->dir = -1; }
        if (hit(px, py, PW, PH, f->x, f->y, 12, 14)) {
            if (vy > 40 && py + PH < f->y + 9) {
                f->alive = false;
                vy = -220;
                c_sfx(SFX_SCORE);
            } else hurt();
        }
    }

    if (hit(px, py, PW, PH, l->door.x, l->door.y, l->door.w, l->door.h)) {
        if (got == ncoins) finish_level();
        else door_msg = 1.0f;
    }
}

static Color sky_a(int i) {
    switch (i) {
    case 0: return P_LAVENDER;
    case 1: return P_SKY;
    case 2: return P_PEACH;
    case 3: return P_MINT;
    default: return P_BUTTER;
    }
}

static Color sky_b(int i) {
    switch (i) {
    case 0: return P_PEACH;
    case 1: return P_CREAM;
    case 2: return P_LAVENDER;
    case 3: return P_CREAM;
    default: return P_PEACH;
    }
}

static Color hill_c(int i) {
    switch (i) {
    case 0: return P_SAGE;
    case 1: return P_MINT;
    case 2: return P_SAGE;
    case 3: return P_SAGE;
    default: return P_MINT;
    }
}

void platform_kit_draw(void) {
    const Level *l = &cur;
    int th = l->sky;
    for (int i = 0; i < 24; i++) {
        float k = (float)i / 24.0f;
        c_rect(0, i * 12.0f, SCREEN_W, 13, mix(sky_a(th), sky_b(th), k));
    }

    c_circle(410, 42, 26, P_BUTTER);
    c_circle(402, 36, 10, (Color){ 255, 235, 185, 255 });
    c_rect(74, 40, 46, 8, P_CREAM);
    c_rect(84, 32, 26, 8, P_CREAM);
    c_rect(330, 64, 52, 8, (Color){ 255, 248, 238, 190 });
    c_rect(342, 56, 28, 8, (Color){ 255, 248, 238, 190 });

    for (float x = 0; x < SCREEN_W; x += 16) {
        float h = 26 + 18 * sinf(x * 0.017f + th) + 8 * sinf(x * 0.041f);
        c_rect(x, 248 - h, 17, h, hill_c(th));
    }

    for (int i = 0; i < l->np; i++) {
        const R *p = &l->p[i];
        c_rect(p->x, p->y, p->w, p->h, P_LAVENDER);
        c_rect(p->x, p->y, p->w, 4, P_CREAM);
        c_rect_lines(p->x, p->y, p->w, p->h, 1, P_PLUM2);
        c_rect(p->x + 3, p->y + p->h - 4, p->w - 6, 2, P_PLUM2);
        for (float bx = p->x + 10; bx < p->x + p->w - 4; bx += 18)
            c_rect(bx, p->y + 5, 1, p->h - 9, (Color){ 61, 47, 66, 50 });
    }

    for (int i = 0; i < ncoins; i++) if (!coins[i].taken) {
        float bob = sinf(GetTime() * 4.0f + i) * 2.2f;
        c_circle(coins[i].x + 5, coins[i].y + 5 + bob, 6, P_BUTTER);
        c_circle(coins[i].x + 5, coins[i].y + 5 + bob, 3, P_CREAM);
        c_rect(coins[i].x + 3, coins[i].y + 1 + bob, 1, 2, (Color){ 255, 248, 238, 210 });
    }

    c_rect(l->door.x, l->door.y, l->door.w, l->door.h, P_PLUM);
    c_rect(l->door.x + 3, l->door.y + 3, l->door.w - 6, l->door.h - 3, P_CREAM);
    c_rect(l->door.x + 3, l->door.y + 3, l->door.w - 6, 4, P_PEACH);
    c_circle(l->door.x + l->door.w - 7, l->door.y + l->door.h * 0.55f, 2, P_BUTTER);
    if (got == ncoins) {
        c_rect_lines(l->door.x - 3, l->door.y - 3, l->door.w + 6, l->door.h + 6, 2,
                     (Color){ 168, 216, 201, 160 });
    } else {
        c_rect(l->door.x + 8, l->door.y + 10, 8, 7, P_ROSE);
        c_rect(l->door.x + 9, l->door.y + 8, 6, 4, P_ROSE);
        c_rect(l->door.x + 10, l->door.y + 10, 4, 4, P_PLUM);
    }

    for (int i = 0; i < nfoes; i++) if (foes[i].alive) {
        float fx = foes[i].x, fy = foes[i].y;
        c_rect(fx + 1, fy + 6, 10, 8, P_ROSE);
        c_rect(fx + 2, fy + 3, 8, 4, P_ROSE);
        c_rect(fx + 3, fy, 2, 3, P_ROSE);
        c_rect(fx + 7, fy, 2, 3, P_ROSE);
        c_rect(fx + 3, fy + 6, 2, 2, P_PLUM);
        c_rect(fx + 7, fy + 6, 2, 2, P_PLUM);
        c_rect(fx + 1, fy + 14, 3, 2, P_PLUM2);
        c_rect(fx + 8, fy + 14, 3, 2, P_PLUM2);
    }

    if (invuln <= 0 || ((int)(invuln * 20) & 1) == 0) {
        float sy = squash > 0 ? 3.0f : 0.0f;
        c_rect(px + 2, py + 2, 8, PH - 2 + sy, (Color){ 61, 47, 66, 40 });
        c_rect(px, py + 2 - sy, PW, PH - 2 + sy, P_SAGE);
        c_rect(px + 1, py, PW - 2, 3 - sy * 0.3f, P_MINT);
        c_rect(px + 3, py + 6, 2, 2, P_CREAM);
        c_rect(px + 7, py + 6, 2, 2, P_CREAM);
        c_rect(px + 4, py + 10, 4, 1, P_PLUM2);
        c_rect(px + 3, py + 13, 2, 3, P_PLUM2);
        c_rect(px + 7, py + 13, 2, 3, P_PLUM2);
        c_rect(px + (vx < 0 ? -1 : PW), py + 7, 2, 4, P_ROSE);
    }

    if (door_msg > 0) {
        c_text_center("COLLECT EVERY STAR", SCREEN_W * 0.5f, 12, 12, P_ROSE);
    }

    if (won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 170 });
        c_rect(SCREEN_W * 0.5f - 130, 82, 260, 104, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 130, 82, 260, 104, 3, P_PLUM);
        c_text_center("ROOM CLEAR", SCREEN_W * 0.5f, 98, 24, P_ROSE);
        c_text_center(TextFormat("STARS %d   LIVES %d", got, lives), SCREEN_W * 0.5f, 136, 12, P_PLUM);
        c_text_center("ENTER FOR NEXT ROOM", SCREEN_W * 0.5f, 156, 8, P_PLUM2);
    }
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 88, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 88, 240, 88, 3, P_PLUM);
        c_text_center("TRY AGAIN", SCREEN_W * 0.5f, 104, 24, P_ROSE);
        c_text_center("R TO RESTART", SCREEN_W * 0.5f, 144, 8, P_PLUM2);
    }
}

const char *platform_kit_hud(void) {
    return TextFormat("ROOM %d   STARS %d/%d   LIVES %d", level + 1, got, ncoins, lives);
}
