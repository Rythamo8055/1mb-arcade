#include "shmup_kit.h"
#include <math.h>
#include <string.h>

static Color mixc(Color a, Color b, float t) {
    return (Color){ (unsigned char)(a.r + (b.r - a.r) * t),
                    (unsigned char)(a.g + (b.g - a.g) * t),
                    (unsigned char)(a.b + (b.b - a.b) * t), 255 };
}

#define MAXE 16
#define MAXB 72
#define MAXP 64
#define MAXD 4

typedef struct { float x, y, base, t, vy, fire; int hp, type; bool alive; } Enemy;
typedef struct { float x, y, vx, vy; bool alive, foe; } Bullet;
typedef struct { float x, y, vx, vy, life, max; Color c; } Particle;
typedef struct { float x, y; bool alive; } Drop;
typedef struct { float x, y, v; int size; } Star;

static Enemy foes[MAXE];
static Bullet shots[MAXB];
static Particle parts[MAXP];
static Drop drops[MAXD];
static Star stars[48];
static float px, py, fire_cd, invuln, power, wave_cd, spawn_cd;
static int lives, score, wave, pending, kills;
static bool over;

static void spawn_stars(void) {
    for (int i = 0; i < 48; i++) {
        stars[i].x = (float)(core_rnd() % SCREEN_W);
        stars[i].y = (float)(core_rnd() % SCREEN_H);
        stars[i].v = 8 + (float)(core_rnd() % 30);
        stars[i].size = 1 + (int)(core_rnd() % 2);
    }
}

static void start_wave(void) {
    wave++;
    // Endless wave formula: 5..12 enemies, with a tightening spawn clock.
    pending = 5 + (wave * 7) % 8;
    spawn_cd = 0.62f - (float)(wave % 4) * 0.06f;
    wave_cd = 0;
}

static void burst(float x, float y, Color c, int n) {
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < MAXP; i++) if (parts[i].life <= 0) {
            float a = (float)(core_rnd() % 628) / 100.0f;
            float sp = 25 + (float)(core_rnd() % 60);
            parts[i] = (Particle){ x, y, cosf(a) * sp, sinf(a) * sp, 0.5f, 0.5f, c };
            break;
        }
    }
}

static void shoot(float x, float y, float vx, float vy, bool foe) {
    for (int i = 0; i < MAXB; i++) if (!shots[i].alive) {
        shots[i] = (Bullet){ x, y, vx, vy, true, foe };
        break;
    }
}

static void spawn_enemy(void) {
    for (int i = 0; i < MAXE; i++) if (!foes[i].alive) {
        int roll = (int)((wave * 37u + core_rnd() % 100u) % 12u);
        int type = 0;
        if (wave >= 3 && roll < 2) type = 2;
        else if (wave >= 2 && roll < 5) type = 1;
        float x = 44 + (float)(core_rnd() % (SCREEN_W - 88));
        foes[i].x = x;
        foes[i].base = x;
        foes[i].y = -16;
        foes[i].t = (float)(core_rnd() % 100) / 40.0f;
        foes[i].vy = type == 2 ? 24.0f + wave * 0.5f :
                     type == 1 ? 52.0f + wave * 0.7f : 34.0f + wave * 1.1f;
        if (foes[i].vy > 120.0f) foes[i].vy = 120.0f;
        foes[i].fire = 1.0f + (float)(core_rnd() % 140) / 100.0f - fminf(wave * 0.02f, 0.5f);
        foes[i].hp = type == 2 ? 3 : type == 1 ? 2 : 1;
        foes[i].type = type;
        foes[i].alive = true;
        return;
    }
}

static void player_hit(void) {
    if (invuln > 0 || over) return;
    lives--;
    power = 0;
    invuln = 2.2f;
    c_shake(5);
    c_sfx(SFX_HIT);
    for (int i = 0; i < MAXB; i++) if (shots[i].alive && shots[i].foe) shots[i].alive = false;
    if (lives <= 0) {
        over = true;
        c_sfx(SFX_GAME_OVER);
    }
}

void shmup_kit_init(void) {
    memset(foes, 0, sizeof foes);
    memset(shots, 0, sizeof shots);
    memset(parts, 0, sizeof parts);
    memset(drops, 0, sizeof drops);
    px = SCREEN_W * 0.5f;
    py = SCREEN_H - 34;
    fire_cd = invuln = power = 0;
    wave = kills = 0;
    lives = 3;
    score = 0;
    over = false;
    spawn_stars();
    start_wave();
}

void shmup_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) shmup_kit_init();
        return;
    }
    if (invuln > 0) invuln -= dt;
    if (power > 0) power -= dt;
    if (fire_cd > 0) fire_cd -= dt;

    int ax = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    int ay = (in.down ? 1 : 0) - (in.up ? 1 : 0);
    px += ax * 170.0f * dt;
    py += ay * 125.0f * dt;
    if (px < 12) px = 12;
    if (px > SCREEN_W - 12) px = SCREEN_W - 12;
    if (py < 24) py = 24;
    if (py > SCREEN_H - 14) py = SCREEN_H - 14;

    if (in.action_down && fire_cd <= 0) {
        if (power > 0) {
            shoot(px, py - 8, -55, -250, false);
            shoot(px, py - 8, 0, -270, false);
            shoot(px, py - 8, 55, -250, false);
        } else shoot(px, py - 8, 0, -270, false);
        fire_cd = power > 0 ? 0.11f : 0.13f;
        c_sfx(SFX_TICK);
    }

    if (pending > 0) {
        spawn_cd -= dt;
        if (spawn_cd <= 0) {
            spawn_enemy();
            pending--;
            spawn_cd = 0.28f;
        }
    } else {
        bool any = false;
        for (int i = 0; i < MAXE; i++) if (foes[i].alive) any = true;
        if (!any) {
            wave_cd += dt;
            if (wave_cd > 1.5f) start_wave();
        }
    }

    for (int i = 0; i < MAXE; i++) if (foes[i].alive) {
        Enemy *e = &foes[i];
        e->t += dt;
        e->y += e->vy * dt;
        e->x = e->base + sinf(e->t * 2.2f + e->type) * (e->type == 2 ? 10.0f : 26.0f);
        e->fire -= dt;
        if (e->fire <= 0 && e->y > 20 && e->y < SCREEN_H - 70) {
            float dx = px - e->x, dy = py - e->y;
            float len = sqrtf(dx * dx + dy * dy);
            if (len < 1) len = 1;
            float sp = 62.0f + fminf(wave * 2.5f, 70.0f);
            if (e->type == 2) {
                for (int k = -1; k <= 1; k++) {
                    float a = atan2f(dy, dx) + k * 0.22f;
                    shoot(e->x, e->y, cosf(a) * sp, sinf(a) * sp, true);
                }
            } else shoot(e->x, e->y, dx / len * sp, dy / len * sp, true);
            e->fire = 1.35f + (float)(core_rnd() % 120) / 100.0f;
        }
        if (e->y > SCREEN_H + 20) e->alive = false;
        if (fabsf(e->x - px) < 14 && fabsf(e->y - py) < 14) {
            e->alive = false;
            burst(e->x, e->y, P_ROSE, 8);
            player_hit();
        }
    }

    for (int i = 0; i < MAXB; i++) if (shots[i].alive) {
        Bullet *b = &shots[i];
        b->x += b->vx * dt;
        b->y += b->vy * dt;
        if (b->x < -8 || b->x > SCREEN_W + 8 || b->y < -8 || b->y > SCREEN_H + 8) {
            b->alive = false;
            continue;
        }
        if (b->foe) {
            if (fabsf(b->x - px) < 7 && fabsf(b->y - py) < 8) {
                b->alive = false;
                player_hit();
            }
        } else {
            for (int k = 0; k < MAXE; k++) if (foes[k].alive) {
                Enemy *e = &foes[k];
                float r = 9.0f + e->type * 2;
                if (fabsf(b->x - e->x) < r && fabsf(b->y - e->y) < r) {
                    b->alive = false;
                    e->hp--;
                    if (e->hp <= 0) {
                        e->alive = false;
                        kills++;
                        score += 100 + e->type * 100;
                        burst(e->x, e->y, e->type == 2 ? P_LAVENDER : P_ROSE, 9);
                        c_sfx(SFX_SCORE);
                        if (kills % 10 == 0) {
                            for (int d = 0; d < MAXD; d++) if (!drops[d].alive) {
                                drops[d] = (Drop){ e->x, e->y, true };
                                break;
                            }
                        }
                    } else {
                        burst(e->x, e->y, P_BUTTER, 3);
                        c_sfx(SFX_HIT);
                    }
                    break;
                }
            }
        }
    }

    for (int i = 0; i < MAXD; i++) if (drops[i].alive) {
        drops[i].y += 34.0f * dt;
        if (drops[i].y > SCREEN_H + 12) drops[i].alive = false;
        if (fabsf(drops[i].x - px) < 11 && fabsf(drops[i].y - py) < 11) {
            drops[i].alive = false;
            power = 9.0f;
            score += 250;
            c_sfx(SFX_LEVEL);
            burst(px, py, P_BUTTER, 8);
        }
    }

    for (int i = 0; i < MAXP; i++) if (parts[i].life > 0) {
        parts[i].life -= dt;
        parts[i].x += parts[i].vx * dt;
        parts[i].y += parts[i].vy * dt;
        parts[i].vx *= 0.97f;
        parts[i].vy *= 0.97f;
    }

    for (int i = 0; i < 48; i++) {
        stars[i].y += stars[i].v * dt;
        if (stars[i].y > SCREEN_H) { stars[i].y = -2; stars[i].x = (float)(core_rnd() % SCREEN_W); }
    }
}

static void draw_ship(float x, float y, float t, bool inv) {
    if (inv && ((int)(t * 22) & 1)) return;
    c_rect(x - 7, y + 2, 14, 5, P_MINT);
    c_rect(x - 4, y - 4, 8, 10, P_SAGE);
    c_rect(x - 2, y - 8, 4, 6, P_CREAM);
    c_rect(x - 8, y + 6, 3, 4, P_PEACH);
    c_rect(x + 5, y + 6, 3, 4, P_PEACH);
    c_rect(x - 1, y + 8, 2, 4 + (int)(sinf(t * 30) * 2), P_BUTTER);
    c_rect(x - 4, y - 1, 2, 2, P_PLUM);
    c_rect(x + 2, y - 1, 2, 2, P_PLUM);
}

void shmup_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    for (int i = 0; i < 12; i++)
        c_rect(0, i * 7, SCREEN_W, 8, mixc((Color){ 88, 69, 96, 255 }, P_PLUM, i / 12.0f));
    c_circle(88, 48, 28, (Color){ 190, 174, 221, 70 });
    c_circle(88, 48, 18, (Color){ 190, 174, 221, 45 });

    for (int i = 0; i < 48; i++) {
        Color c = i % 5 == 0 ? P_BUTTER : i % 3 == 0 ? P_LAVENDER : P_CREAM;
        c_rect(stars[i].x, stars[i].y, (float)stars[i].size, (float)stars[i].size, c);
    }

    for (int i = 0; i < MAXD; i++) if (drops[i].alive) {
        float t = GetTime() * 4;
        c_circle(drops[i].x, drops[i].y, 7, P_BUTTER);
        DrawPoly((Vector2){ drops[i].x, drops[i].y }, 4, 5, t, P_CREAM);
        c_rect_lines(drops[i].x - 9, drops[i].y - 9, 18, 18, 1, (Color){ 255, 248, 238, 120 });
    }

    for (int i = 0; i < MAXE; i++) if (foes[i].alive) {
        Enemy *e = &foes[i];
        if (e->type == 2) {
            DrawPoly((Vector2){ e->x, e->y }, 6, 13, GetTime() * 40, P_LAVENDER);
            c_circle(e->x, e->y, 5, P_PLUM);
            c_rect(e->x - 2, e->y - 2, 4, 4, P_CREAM);
        } else if (e->type == 1) {
            DrawPoly((Vector2){ e->x, e->y }, 3, 12, 180, P_PEACH);
            c_circle(e->x, e->y, 4, P_PLUM);
        } else {
            DrawPoly((Vector2){ e->x, e->y }, 4, 10, 45 + sinf(e->t * 3) * 20, P_ROSE);
            c_rect(e->x - 2, e->y - 2, 4, 4, P_CREAM);
        }
        if (e->hp > 1) {
            c_rect(e->x - 8, e->y - 16, 16, 2, P_PLUM2);
            c_rect(e->x - 8, e->y - 16, 16.0f * (float)e->hp / (e->type == 2 ? 3.0f : 2.0f), 2, P_MINT);
        }
    }

    for (int i = 0; i < MAXB; i++) if (shots[i].alive) {
        if (shots[i].foe) c_circle(shots[i].x, shots[i].y, 3, P_ROSE);
        else c_rect(shots[i].x - 1, shots[i].y - 5, 2, 7, P_CREAM);
    }

    for (int i = 0; i < MAXP; i++) if (parts[i].life > 0) {
        float k = parts[i].life / parts[i].max;
        Color c = parts[i].c;
        c.a = (unsigned char)(255 * k);
        c_circle(parts[i].x, parts[i].y, 1.5f + 2.0f * k, c);
    }

    draw_ship(px, py, GetTime(), invuln > 0);
    if (power > 0) {
        c_rect_lines(px - 11, py - 11, 22, 22, 1, (Color){ 245, 226, 160, 150 });
    }

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 130, 80, 260, 110, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 130, 80, 260, 110, 3, P_PLUM);
        c_text_center("GAME OVER", SCREEN_W * 0.5f, 96, 24, P_ROSE);
        c_text_center(TextFormat("SCORE %d   WAVE %d", score, wave), SCREEN_W * 0.5f, 136, 12, P_PLUM);
        c_text_center("R TO FLY AGAIN", SCREEN_W * 0.5f, 156, 8, P_PLUM2);
    }
}

const char *shmup_kit_hud(void) {
    return TextFormat("SCORE %d   WAVE %d   LIVES %d", score, wave, lives);
}
