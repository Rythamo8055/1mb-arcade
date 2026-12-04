#include "onedungeon_kit.h"
#include <math.h>
#include <string.h>

#define NOBJ 8
#define GROUND 226.0f
#define HX 92.0f

typedef struct { float x, y; int type; bool alive; } Obj;
static Obj obj[NOBJ];
static float py, vy, speed, spawn_t, attack_t, invuln, scroll;
static int hearts, score;
static bool over;

void onedungeon_kit_init(void) {
    py = GROUND - 18; vy = 0; speed = 135; spawn_t = 1.2f;
    attack_t = invuln = scroll = 0; hearts = 3; score = 0; over = false;
    for (int i = 0; i < NOBJ; i++) obj[i].alive = false;
    c_sfx(SFX_START);
}

static void spawn_obj(void) {
    for (int i = 0; i < NOBJ; i++) if (!obj[i].alive) {
        int t = (int)(core_rnd() % 10);
        obj[i].type = t < 5 ? 0 : t < 8 ? 1 : 2;
        obj[i].x = 520 + (float)(core_rnd() % 160);
        obj[i].y = obj[i].type == 2 ? GROUND - 42 - (float)(core_rnd() % 35) : GROUND - 16;
        obj[i].alive = true;
        return;
    }
}

void onedungeon_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm || in.action) onedungeon_kit_init();
        return;
    }
    if (in.restart) { onedungeon_kit_init(); return; }
    if (invuln > 0) invuln -= dt;
    if (attack_t > 0) attack_t -= dt;
    scroll += speed * dt;
    speed += dt * 1.6f;

    bool near_enemy = false;
    for (int i = 0; i < NOBJ; i++) if (obj[i].alive && obj[i].type == 1) {
        float d = obj[i].x - (HX + 18);
        if (d > -10 && d < 66) near_enemy = true;
    }
    if (in.action || in.confirm) {
        if (near_enemy) {
            attack_t = 0.22f;
            c_sfx(SFX_HIT);
            for (int i = 0; i < NOBJ; i++) if (obj[i].alive && obj[i].type == 1) {
                if (obj[i].x > HX - 10 && obj[i].x < HX + 90) {
                    obj[i].alive = false; score += 40; c_sfx(SFX_SCORE);
                }
            }
        } else if (py >= GROUND - 19) {
            vy = -280;
            c_sfx(SFX_TICK);
        }
    }

    vy += 760 * dt;
    py += vy * dt;
    if (py > GROUND - 18) { py = GROUND - 18; vy = 0; }

    spawn_t -= dt;
    if (spawn_t <= 0) { spawn_obj(); spawn_t = 0.75f; }

    for (int i = 0; i < NOBJ; i++) if (obj[i].alive) {
        obj[i].x -= speed * dt;
        if (obj[i].x < -40) obj[i].alive = false;
        if (obj[i].type == 2 && fabsf(obj[i].x - HX) < 18 && fabsf(obj[i].y - py) < 22) {
            obj[i].alive = false; score += 15; c_sfx(SFX_COIN);
        }
        if (obj[i].type == 0 && fabsf(obj[i].x - HX) < 16 && py + 18 > GROUND - 16) {
            if (invuln <= 0) { hearts--; invuln = 1.2f; c_sfx(SFX_HIT); }
            obj[i].alive = false;
        }
        if (obj[i].type == 1 && fabsf(obj[i].x - HX) < 22 && fabsf(obj[i].y - py) < 30) {
            if (attack_t > 0) { obj[i].alive = false; score += 40; }
            else if (invuln <= 0) { hearts--; invuln = 1.2f; c_sfx(SFX_HIT); obj[i].alive = false; }
        }
    }
    if (hearts <= 0) { over = true; c_sfx(SFX_GAME_OVER); }
}

void onedungeon_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    for (int y = 0; y < 7; y++) for (int x = -1; x < 16; x++) {
        float bx = x * 42 - fmodf(scroll * 0.3f, 42);
        c_rect(bx, y * 32 + 8, 40, 28, (y + x) & 1 ? (Color){ 76, 59, 84, 255 } : (Color){ 86, 68, 94, 255 });
    }
    c_rect(0, GROUND, SCREEN_W, 44, P_LAVENDER);
    for (int x = -1; x < 16; x++) {
        float bx = x * 42 - fmodf(scroll, 42);
        c_rect(bx, GROUND, 42, 4, P_CREAM);
    }
    for (int i = 0; i < NOBJ; i++) if (obj[i].alive) {
        if (obj[i].type == 0) {
            for (int k = 0; k < 3; k++) c_rect(obj[i].x + k * 7, GROUND - 10, 5, 10, P_ROSE);
        } else if (obj[i].type == 1) {
            c_circle(obj[i].x, obj[i].y, 9, P_ROSE);
            c_rect(obj[i].x - 6, obj[i].y - 8, 2, 3, P_PLUM);
            c_rect(obj[i].x + 4, obj[i].y - 8, 2, 3, P_PLUM);
            c_rect(obj[i].x - 4, obj[i].y + 2, 8, 2, P_PLUM2);
        } else {
            c_circle(obj[i].x, obj[i].y, 5, P_BUTTER);
            c_rect(obj[i].x - 1, obj[i].y - 1, 2, 2, P_CREAM);
        }
    }
    if (invuln <= 0 || ((int)(invuln * 18) & 1) == 0) {
        c_rect(HX, py + 2, 18, 16, P_SAGE);
        c_rect(HX + 2, py, 14, 4, P_MINT);
        c_rect(HX + 4, py + 5, 2, 2, P_CREAM);
        c_rect(HX + 11, py + 5, 2, 2, P_CREAM);
        c_rect(HX + 7, py + 10, 4, 2, P_ROSE);
        c_rect(HX - 4, py + 14, 4, 3, P_PLUM2);
        c_rect(HX + 16, py + 14, 4, 3, P_PLUM2);
    }
    if (attack_t > 0) c_line(HX + 18, py + 6, HX + 48, py - 4, P_BUTTER);
    c_text_center(TextFormat("%d", score), 240, 8, 16, P_CREAM);
    c_text_center("ONE BUTTON DUNGEON", 240, 28, 8, P_LAVENDER);
    for (int i = 0; i < hearts; i++) c_circle(18 + i * 16, 20, 5, P_ROSE);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(120, 84, 240, 96, P_CREAM);
        c_rect_lines(120, 84, 240, 96, 3, P_PLUM);
        c_text_center("DUNGEON WINS", 240, 100, 24, P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), 240, 138, 8, P_PLUM);
        c_text_center("R TO RUN AGAIN", 240, 156, 8, P_PLUM2);
    }
}

const char *onedungeon_kit_hud(void) {
    return TextFormat("SCORE %d   HEARTS %d", score, hearts);
}
