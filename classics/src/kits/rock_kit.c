#include "rock_kit.h"
#include <math.h>
#include <string.h>

typedef struct { float x, y, vx, vy, a; } Ship;
typedef struct { float x, y, vx, vy; int size; bool alive; float flash; } Rock;
typedef struct { float x, y, vx, vy; float life; bool alive, enemy; } Bullet;
typedef struct { float x, y, vx; int type; float fire; bool alive; } Saucer;

static Ship ship;
static Rock rocks[28];
static Bullet bullets[16];
static Saucer saucer;
static int score, lives, invuln, extra;
static float saucer_t, fire_cd, sat_x, sat_y, sat_vx, sat_t;
static bool sat_on;
static bool over;

static void wrap(float *x, float *y) {
    if (*x < 0) *x += SCREEN_W;
    if (*x > SCREEN_W) *x -= SCREEN_W;
    if (*y < 0) *y += SCREEN_H;
    if (*y > SCREEN_H) *y -= SCREEN_H;
}

static void spawn_rock(int i, float x, float y, int size) {
    rocks[i].x = x; rocks[i].y = y;
    rocks[i].size = size; rocks[i].alive = true; rocks[i].flash = 0;
    float a = (core_rnd() % 628) / 100.0f;
    float s = 18 + size * 8 + core_rnd() % 16;
    rocks[i].vx = cosf(a) * s;
    rocks[i].vy = sinf(a) * s;
}

static void start_ship(void) {
    ship.x = SCREEN_W * 0.5f; ship.y = SCREEN_H * 0.5f;
    ship.vx = ship.vy = 0; ship.a = -1.5708f;
    invuln = 120; fire_cd = 0;
}

static void reset_wave(void) {
    for (int i = 0; i < 4; i++) spawn_rock(i, 50 + i * 120, 60 + (i & 1) * 40, 3);
    for (int i = 4; i < 28; i++) rocks[i].alive = false;
    for (int i = 0; i < 16; i++) bullets[i].alive = false;
}

void rock_kit_init(void) {
    memset(&saucer, 0, sizeof saucer);
    score = 0; lives = 3; extra = 1; over = false; sat_on = false; sat_t = 5;
    reset_wave(); start_ship(); saucer_t = 8.0f;
}

static void shoot(void) {
    for (int i = 0; i < 16; i++) if (!bullets[i].alive) {
        bullets[i] = (Bullet){ ship.x, ship.y, cosf(ship.a) * 300 + ship.vx,
                               sinf(ship.a) * 300 + ship.vy, 1.4f, true, false };
        c_sfx(SFX_HIT);
        return;
    }
}

static void split_rock(Rock *r) {
    if (r->size > 1) {
        for (int n = 0; n < 2; n++) for (int i = 0; i < 28; i++) if (!rocks[i].alive) {
            spawn_rock(i, r->x, r->y, r->size - 1);
            rocks[i].vx += (n ? 20 : -20);
            rocks[i].vy += (n ? -15 : 15);
            break;
        }
    }
    r->alive = false;
}

static void hit_ship(void) {
    if (invuln > 0) return;
    lives--;
    c_sfx(SFX_GAME_OVER);
    c_shake(2.2f);
    if (lives <= 0) over = true;
    else start_ship();
}

void rock_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) rock_kit_init();
        return;
    }
    if (invuln > 0) invuln--;
    if (in.left) ship.a -= 3.6f * dt;
    if (in.right) ship.a += 3.6f * dt;
    if (in.up) {
        ship.vx += cosf(ship.a) * 100 * dt;
        ship.vy += sinf(ship.a) * 100 * dt;
    }
    ship.vx *= 0.995f; ship.vy *= 0.995f;
    ship.x += ship.vx * dt; ship.y += ship.vy * dt;
    wrap(&ship.x, &ship.y);
    if (in.h_key) {
        ship.x = 20 + core_rnd() % (SCREEN_W - 40);
        ship.y = 20 + core_rnd() % (SCREEN_H - 40);
        if (core_rnd() % 5 == 0) hit_ship();
        c_sfx(SFX_TICK);
    }
    fire_cd -= dt;
    if (in.action && fire_cd <= 0) { shoot(); fire_cd = 0.16f; }

    for (int i = 0; i < 16; i++) if (bullets[i].alive) {
        bullets[i].x += bullets[i].vx * dt;
        bullets[i].y += bullets[i].vy * dt;
        bullets[i].life -= dt;
        wrap(&bullets[i].x, &bullets[i].y);
        if (bullets[i].life <= 0) bullets[i].alive = false;
        if (bullets[i].enemy) {
            float dx = ship.x - bullets[i].x, dy = ship.y - bullets[i].y;
            if (dx * dx + dy * dy < 10 * 10) { bullets[i].alive = false; hit_ship(); }
            continue;
        }
        for (int r = 0; r < 28; r++) if (rocks[r].alive) {
            float dx = bullets[i].x - rocks[r].x, dy = bullets[i].y - rocks[r].y;
            // Include the bullet radius so edge hits register clearly.
            float rad = 9 + rocks[r].size * 6;
            if (dx * dx + dy * dy < rad * rad) {
                bullets[i].alive = false;
                rocks[r].flash = 0.18f;
                score += rocks[r].size == 3 ? 20 : rocks[r].size == 2 ? 50 : 100;
                if (score >= 10000 && extra) { extra = 0; lives++; c_sfx(SFX_LEVEL); }
                split_rock(&rocks[r]);
                c_sfx(SFX_SCORE);
                break;
            }
        }
    }

    for (int i = 0; i < 28; i++) if (rocks[i].alive) {
        rocks[i].x += rocks[i].vx * dt;
        rocks[i].y += rocks[i].vy * dt;
        wrap(&rocks[i].x, &rocks[i].y);
        float dx = ship.x - rocks[i].x, dy = ship.y - rocks[i].y;
        float rad = 8 + rocks[i].size * 6 - 1;
        if (dx * dx + dy * dy < rad * rad) hit_ship();
        if (rocks[i].flash > 0) rocks[i].flash -= dt;
    }

    saucer_t -= dt;
    if (!saucer.alive && saucer_t <= 0) {
        saucer.alive = true;
        saucer.type = core_rnd() % 2;
        saucer.y = 40 + core_rnd() % (SCREEN_H - 80);
        saucer.x = core_rnd() % 2 ? -20 : SCREEN_W + 20;
        saucer.vx = saucer.x < 0 ? 45 + saucer.type * 30 : -(45 + saucer.type * 30);
        saucer.fire = 1.2f;
        saucer_t = 12 + core_rnd() % 8;
    }
    if (saucer.alive) {
        saucer.x += saucer.vx * dt;
        if (saucer.x < -40 || saucer.x > SCREEN_W + 40) saucer.alive = false;
        saucer.fire -= dt;
        if (saucer.fire <= 0) {
            saucer.fire = 1.8f;
            for (int i = 0; i < 16; i++) if (!bullets[i].alive) {
                float a = atan2f(ship.y - saucer.y, ship.x - saucer.x);
                bullets[i] = (Bullet){ saucer.x, saucer.y, cosf(a) * 160, sinf(a) * 160, 2.0f, true, true };
                break;
            }
        }
        float dx = ship.x - saucer.x, dy = ship.y - saucer.y;
        if (dx * dx + dy * dy < 18 * 18) hit_ship();
        for (int i = 0; i < 16; i++) if (bullets[i].alive) {
            float bx = bullets[i].x - saucer.x, by = bullets[i].y - saucer.y;
            if (bx * bx + by * by < 20 * 20) {
                bullets[i].alive = false;
                score += saucer.type ? 1000 : 200;
                saucer.alive = false;
                c_sfx(SFX_SCORE);
                break;
            }
        }
    }

    sat_t -= dt;
    if (!sat_on && sat_t <= 0) {
        sat_on = true;
        sat_y = 30 + core_rnd() % (SCREEN_H - 60);
        sat_x = core_rnd() % 2 ? -10 : SCREEN_W + 10;
        sat_vx = sat_x < 0 ? 55 : -55;
        sat_t = 18 + core_rnd() % 10;
    }
    if (sat_on) {
        sat_x += sat_vx * dt;
        if (sat_x < -20 || sat_x > SCREEN_W + 20) sat_on = false;
        for (int i = 0; i < 16; i++) if (bullets[i].alive && !bullets[i].enemy) {
            float dx = bullets[i].x - sat_x, dy = bullets[i].y - sat_y;
            if (dx * dx + dy * dy < 12 * 12) {
                bullets[i].alive = false; sat_on = false; score += 200; c_sfx(SFX_SCORE);
                break;
            }
        }
    }
}

void rock_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    for (int i = 0; i < 50; i++) {
        int x = (i * 97 + 13) % SCREEN_W, y = (i * 53 + 7) % SCREEN_H;
        c_rect(x, y, (i % 5 == 0) ? 2 : 1, 1, (Color){ 255, 248, 238, 70 + (i % 4) * 20 });
    }

    for (int i = 0; i < 28; i++) if (rocks[i].alive) {
        float r = 8 + rocks[i].size * 6;
        float px[9], py[9];
        for (int k = 0; k < 9; k++) {
            float a = k * 0.785398f;
            float rr = r * (0.78f + 0.22f * sinf(i * 2.1f + k * 1.7f));
            if (k == 8) { px[k] = px[0]; py[k] = py[0]; }
            else { px[k] = rocks[i].x + cosf(a) * rr; py[k] = rocks[i].y + sinf(a) * rr; }
        }
        c_circle(rocks[i].x, rocks[i].y, r * 0.55f, (Color){ 168, 216, 201, 26 });
        for (int k = 0; k < 8; k++) DrawLineEx((Vector2){ px[k], py[k] }, (Vector2){ px[k + 1], py[k + 1] }, 2, P_MINT);
        if (rocks[i].flash > 0) {
            c_circle(rocks[i].x, rocks[i].y, r + 4, (Color){ 245, 226, 160, 80 });
            c_rect_lines(rocks[i].x - r - 4, rocks[i].y - r - 4, (r + 4) * 2, (r + 4) * 2, 1, P_BUTTER);
        }
    }
    for (int i = 0; i < 16; i++) if (bullets[i].alive)
        c_rect(bullets[i].x - 1, bullets[i].y - 1, 3, 3, bullets[i].enemy ? P_ROSE : P_BUTTER);

    if (saucer.alive) {
        c_rect(saucer.x - 16, saucer.y - 5, 32, 10, saucer.type ? P_ROSE : P_LAVENDER);
        c_rect(saucer.x - 9, saucer.y - 10, 18, 5, P_CREAM);
    }
    if (sat_on) {
        DrawRectangle((int)sat_x - 5, (int)sat_y - 5, 10, 10, P_CREAM);
        DrawRectangle((int)sat_x - 2, (int)sat_y - 2, 4, 4, P_SKY);
        DrawLineEx((Vector2){ sat_x - 9, sat_y }, (Vector2){ sat_x + 9, sat_y }, 1, P_SKY);
    }
    if (!over) {
        if (invuln > 0 && (invuln / 5) % 2) {
            // blink
        } else {
            float a = ship.a;
            float x = ship.x, y = ship.y;
            DrawTriangle((Vector2){ x + cosf(a) * 12, y + sinf(a) * 12 },
                         (Vector2){ x + cosf(a + 2.5f) * 9, y + sinf(a + 2.5f) * 9 },
                         (Vector2){ x + cosf(a - 2.5f) * 9, y + sinf(a - 2.5f) * 9 }, P_CREAM);
            c_rect(x - 2, y - 2, 4, 4, P_BUTTER);
        }
    }
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 88, 3, P_PLUM);
        c_text_center("GAME OVER", SCREEN_W * 0.5f, 100, 28, P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), SCREEN_W * 0.5f, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 158, 8, P_PLUM2);
    }
}

const char *rock_kit_hud(void) {
    return TextFormat("SCORE %d   LIVES %d", score, lives);
}
