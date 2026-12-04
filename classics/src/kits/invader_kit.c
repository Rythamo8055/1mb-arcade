#include "invader_kit.h"
#include <math.h>
#include <string.h>

#define ICOLS 11
#define IROWS 5
#define ICELL 24
#define IROW_H 16
#define SHIELDS 4
#define SW 12
#define SH 4

static unsigned char inv[IROWS][ICOLS];
static unsigned char shield[SHIELDS][SW][SH];
static float ix, iy, idir, step_t, speed;
static float px, bullet_x, bullet_y;
static bool bullet_on, over, won;
static int score, lives, alive, extra;
static float ebullet_x[4], ebullet_y[4], efire_t;
static bool ebullet_on[4];
static float ufo_x, ufo_t;
static bool ufo_on;
static int ufo_val;

static void reset_shields(void) {
    for (int s = 0; s < SHIELDS; s++) for (int x = 0; x < SW; x++) for (int y = 0; y < SH; y++)
        shield[s][x][y] = 1;
}

void invader_kit_init(void) {
    memset(inv, 1, sizeof inv);
    reset_shields();
    ix = 52; iy = 34; idir = 1; step_t = 0; speed = 0.55f;
    px = 240; bullet_on = false;
    for (int i = 0; i < 4; i++) ebullet_on[i] = false;
    efire_t = 1.0f; score = 0; lives = 3; alive = ICOLS * IROWS; extra = 1;
    over = won = false;
    ufo_on = false; ufo_t = 10.0f; ufo_val = 100;
}

static void player_hit(void) {
    lives--;
    c_sfx(SFX_GAME_OVER);
    c_shake(2.0f);
    if (lives <= 0) over = true;
    px = 240;
    for (int i = 0; i < 4; i++) ebullet_on[i] = false;
}

static void ufo_spawn(void) {
    ufo_on = true;
    ufo_x = -20;
    ufo_t = 0;
    int v[4] = { 50, 100, 150, 300 };
    ufo_val = v[core_rnd() % 4];
}

void invader_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm) invader_kit_init();
        return;
    }
    if (in.left) px -= 150 * dt;
    if (in.right) px += 150 * dt;
    if (px < 18) px = 18;
    if (px > SCREEN_W - 18) px = SCREEN_W - 18;

    if (in.action && !bullet_on) {
        bullet_on = true; bullet_x = px; bullet_y = 234;
        c_sfx(SFX_TICK);
    }
    if (bullet_on) {
        bullet_y -= 300 * dt;
        if (bullet_y < 10) bullet_on = false;
        bool hit = false;
        for (int r = 0; r < IROWS && !hit; r++) for (int c = 0; c < ICOLS; c++) if (inv[r][c]) {
            float x = ix + c * ICELL, y = iy + r * IROW_H;
            if (bullet_x > x && bullet_x < x + 18 && bullet_y > y && bullet_y < y + 12) {
                inv[r][c] = 0; alive--; bullet_on = false; hit = true;
                int pts = r < 2 ? 30 : r == 2 ? 20 : 10;
                score += pts;
                if (score >= 1500 && extra) { extra = 0; lives++; c_sfx(SFX_LEVEL); }
                if (alive <= 0) { won = true; c_sfx(SFX_LEVEL); }
                c_sfx(SFX_SCORE);
                break;
            }
        }
        if (!hit) for (int s = 0; s < SHIELDS; s++) {
            float sx = 34 + s * 110, sy = 210;
            for (int x = 0; x < SW; x++) for (int y = 0; y < SH; y++) if (shield[s][x][y]) {
                float bx = sx + x * 4, by = sy + y * 4;
                if (bullet_x > bx && bullet_x < bx + 4 && bullet_y > by && bullet_y < by + 4) {
                    shield[s][x][y] = 0; bullet_on = false; hit = true; break;
                }
            }
            if (hit) break;
        }
    }

    if (ufo_on) {
        ufo_x += 70 * dt;
        if (ufo_x > SCREEN_W + 20) ufo_on = false;
        if (bullet_on && bullet_y < 30 && bullet_x > ufo_x - 14 && bullet_x < ufo_x + 14) {
            score += ufo_val; ufo_on = false; bullet_on = false; c_sfx(SFX_SCORE);
        }
    } else {
        ufo_t -= dt;
        if (ufo_t <= 0) { ufo_spawn(); ufo_t = 14 + core_rnd() % 8; }
    }

    step_t += dt;
    speed = 0.55f - (55 - alive) * 0.0065f;
    if (speed < 0.08f) speed = 0.08f;
    if (step_t >= speed) {
        step_t = 0;
        ix += idir * 6;
        bool edge = false;
        for (int r = 0; r < IROWS; r++) for (int c = 0; c < ICOLS; c++) if (inv[r][c]) {
            float x = ix + c * ICELL;
            if (x < 16 || x + 18 > SCREEN_W - 16) edge = true;
        }
        if (edge) {
            idir = -idir;
            iy += 8;
            if (iy > 204) { over = true; c_sfx(SFX_GAME_OVER); }
        }
    }

    efire_t -= dt;
    if (efire_t <= 0) {
        efire_t = 0.7f + (core_rnd() % 100) / 100.0f;
        for (int i = 0; i < 4; i++) if (!ebullet_on[i]) {
            int r = IROWS - 1;
            int c = core_rnd() % ICOLS;
            while (r >= 0 && !inv[r][c]) r--;
            if (r >= 0) {
                ebullet_on[i] = true;
                ebullet_x[i] = ix + c * ICELL + 9;
                ebullet_y[i] = iy + r * IROW_H + 16;
            }
            break;
        }
    }
    for (int i = 0; i < 4; i++) if (ebullet_on[i]) {
        ebullet_y[i] += 130 * dt;
        if (ebullet_y[i] > SCREEN_H) ebullet_on[i] = false;
        if (ebullet_y[i] > 228 && fabsf(ebullet_x[i] - px) < 12) { ebullet_on[i] = false; player_hit(); }
        for (int s = 0; s < SHIELDS; s++) {
            float sx = 34 + s * 110, sy = 210;
            if (ebullet_y[i] > sy && ebullet_y[i] < sy + SH * 4 && ebullet_x[i] > sx && ebullet_x[i] < sx + SW * 4) {
                int gx = (int)((ebullet_x[i] - sx) / 4), gy = (int)((ebullet_y[i] - sy) / 4);
                if (gx >= 0 && gx < SW && gy >= 0 && gy < SH && shield[s][gx][gy]) {
                    shield[s][gx][gy] = 0; ebullet_on[i] = false;
                }
            }
        }
    }
}

static void invader_shape(float x, float y, int color) {
    Color c = color ? P_ROSE : P_MINT;
    c_rect(x + 4, y, 10, 4, c);
    c_rect(x, y + 4, 18, 4, c);
    c_rect(x + 2, y + 8, 14, 3, c);
    c_rect(x, y + 11, 4, 3, c);
    c_rect(x + 14, y + 11, 4, 3, c);
    c_rect(x + 4, y + 3, 2, 2, P_PLUM);
    c_rect(x + 12, y + 3, 2, 2, P_PLUM);
}

void invader_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    for (int i = 0; i < 40; i++) c_rect((i * 83 + 11) % SCREEN_W, (i * 47 + 7) % SCREEN_H, 1, 1, (Color){ 255, 248, 238, 70 });

    for (int r = 0; r < IROWS; r++) for (int c = 0; c < ICOLS; c++) if (inv[r][c])
        invader_shape(ix + c * ICELL, iy + r * IROW_H, r < 2 ? 1 : 0);

    if (ufo_on) {
        c_rect(ufo_x - 14, 20, 28, 6, P_ROSE);
        c_rect(ufo_x - 6, 16, 12, 5, P_BUTTER);
        c_rect(ufo_x - 2, 18, 4, 2, P_PLUM);
    }

    for (int s = 0; s < SHIELDS; s++) {
        float sx = 34 + s * 110, sy = 210;
        for (int x = 0; x < SW; x++) for (int y = 0; y < SH; y++) if (shield[s][x][y])
            c_rect(sx + x * 4, sy + y * 4, 4, 4, P_MINT);
    }

    c_rect(px - 10, 236, 20, 4, P_CREAM);
    c_rect(px - 2, 232, 4, 4, P_BUTTER);
    if (bullet_on) c_rect(bullet_x, bullet_y, 2, 6, P_BUTTER);
    for (int i = 0; i < 4; i++) if (ebullet_on[i])
        c_rect(ebullet_x[i], ebullet_y[i], 2, 6, P_ROSE);

    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 88, 3, P_PLUM);
        c_text_center(won ? "INVASION CLEARED" : "GAME OVER", SCREEN_W * 0.5f, 100, 28, won ? P_PLUM : P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), SCREEN_W * 0.5f, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 158, 8, P_PLUM2);
    }
}

const char *invader_kit_hud(void) {
    return TextFormat("SCORE %d   LIVES %d   LEFT %d", score, lives, alive);
}
