#include "racer_kit.h"
#include <math.h>

#define ROAD_HALF 150.0f
#define PLAYER_Y 220.0f
#define CARS 8
#define DECOR 18

typedef struct { float z, speed, lane; bool passed; } Traffic;
typedef struct { float z; int side, type; float off; } Decor;

static Traffic cars[CARS];
static Decor dec[DECOR];
static float px, speed, dist, invuln;
static int lives, score;
static bool over;

static float road_cx(float z) {
    return SCREEN_W * 0.5f + sinf(z * 0.0021f) * 58.0f + sinf(z * 0.0063f + 1.4f) * 16.0f;
}

static int stage(void) { return 1 + (int)(dist / 1000.0f); }

static void place_car(int i, bool far) {
    cars[i].lane = (float)(core_rnd() % 4) - 1.5f;
    cars[i].speed = 44.0f + (float)(core_rnd() % 50) + (stage() - 1) * 5.0f;
    cars[i].z = dist + (far ? 260.0f + (float)(core_rnd() % 220)
                            : 150.0f + (float)i * 42.0f + (float)(core_rnd() % 60));
    cars[i].passed = false;
}

void racer_kit_init(void) {
    px = SCREEN_W * 0.5f;
    speed = 120;
    dist = 0;
    invuln = 0;
    lives = 3;
    score = 0;
    over = false;
    for (int i = 0; i < CARS; i++) place_car(i, false);
    for (int i = 0; i < DECOR; i++) {
        dec[i].z = 30.0f + i * 42.0f;
        dec[i].side = i & 1 ? 1 : -1;
        dec[i].type = (int)(core_rnd() % 3);
        dec[i].off = (float)(core_rnd() % 60);
    }
}

static void crash(void) {
    if (invuln > 0) return;
    lives--;
    invuln = 2.0f;
    speed = 55;
    c_shake(6);
    c_sfx(SFX_HIT);
    if (lives <= 0) {
        over = true;
        c_sfx(SFX_GAME_OVER);
    }
}

void racer_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) racer_kit_init();
        return;
    }
    if (in.restart) { racer_kit_init(); return; }
    if (invuln > 0) invuln -= dt;

    float target = 125.0f + (stage() - 1) * 8.0f;
    if (target > 260.0f) target = 260.0f;
    if (in.up) speed += 52.0f * dt;
    else if (in.down) speed -= 62.0f * dt;
    else speed += (target - speed) * 0.55f * dt;
    if (speed < 55) speed = 55;
    float maxsp = 205.0f + (stage() - 1) * 10.0f;
    if (maxsp > 300.0f) maxsp = 300.0f;
    if (speed > maxsp) speed = maxsp;

    px += ((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 195.0f * dt;
    dist += speed * dt;
    float center = road_cx(dist);
    if (px < center - ROAD_HALF + 15) px = center - ROAD_HALF + 15;
    if (px > center + ROAD_HALF - 15) px = center + ROAD_HALF - 15;

    for (int i = 0; i < CARS; i++) {
        Traffic *c = &cars[i];
        c->z += c->speed * dt;
        if (!c->passed && c->z < dist - 8) {
            c->passed = true;
            score += 100 + (stage() - 1) * 20;
            c_sfx(SFX_COIN);
        }
        if (c->z < dist - 90) { place_car(i, true); continue; }
        float cy = PLAYER_Y - (c->z - dist);
        float cx = road_cx(c->z) + c->lane * 70.0f;
        if (invuln <= 0 && fabsf(cy - PLAYER_Y) < 24 && fabsf(cx - px) < 20) {
            crash();
            c->z = dist + 320;
            c->passed = false;
        }
    }

    for (int i = 0; i < DECOR; i++) {
        if (dec[i].z < dist - 30) {
            dec[i].z = dist + 260 + (float)(core_rnd() % 160);
            dec[i].side = core_rnd() & 1 ? 1 : -1;
            dec[i].type = (int)(core_rnd() % 3);
            dec[i].off = (float)(core_rnd() % 60);
        }
    }

}

static void draw_car(float x, float y, Color body, bool player) {
    float w = player ? 24 : 22, h = player ? 40 : 36;
    c_rect(x - w * 0.5f + 2, y - h * 0.5f + 3, w, h, (Color){ 61, 47, 66, 55 });
    c_rect(x - w * 0.5f, y - h * 0.5f, w, h, body);
    c_rect_lines(x - w * 0.5f, y - h * 0.5f, w, h, 1, P_PLUM);
    c_rect(x - w * 0.5f + 3, y - h * 0.32f, w - 6, 7, P_CREAM);
    c_rect(x - w * 0.5f + 4, y + h * 0.12f, w - 8, 5, (Color){ 61, 47, 66, 70 });
    c_rect(x - w * 0.5f - 2, y - h * 0.32f, 2, 8, P_PLUM2);
    c_rect(x + w * 0.5f, y - h * 0.32f, 2, 8, P_PLUM2);
    c_rect(x - w * 0.5f - 2, y + h * 0.18f, 2, 8, P_PLUM2);
    c_rect(x + w * 0.5f, y + h * 0.18f, 2, 8, P_PLUM2);
    if (player) {
        c_rect(x - 2, y + h * 0.5f - 2, 4, 4, P_BUTTER);
        c_rect(x - 3, y - h * 0.5f + 2, 6, 2, P_PEACH);
    }
}

void racer_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_MINT);
    for (int y = 0; y < SCREEN_H; y += 30) {
        if (((int)((dist + y) / 30.0f)) & 1) c_rect(0, y, SCREEN_W, 30, P_SAGE);
    }

    for (int y = 0; y < SCREEN_H; y += 3) {
        float world = dist + (PLAYER_Y - y);
        float cx = road_cx(world);
        int stripe = ((int)(world / 24.0f)) & 1;
        c_rect(cx - ROAD_HALF, y, ROAD_HALF * 2, 4, stripe ? P_PLUM2 : (Color){ 78, 61, 86, 255 });
        c_rect(cx - ROAD_HALF, y, 5, 4, P_CREAM);
        c_rect(cx + ROAD_HALF - 5, y, 5, 4, P_CREAM);
        if (((int)(world / 26.0f)) & 1) {
            for (int l = -1; l <= 1; l++)
                c_rect(cx + l * 75.0f - 1, y, 3, 11, (Color){ 245, 226, 160, 210 });
        }
    }

    for (int i = 0; i < DECOR; i++) {
        float y = PLAYER_Y - (dec[i].z - dist);
        if (y < -30 || y > SCREEN_H + 30) continue;
        float x = road_cx(dec[i].z) + dec[i].side * (174.0f + dec[i].off);
        if (dec[i].type == 0) {
            c_rect(x - 3, y + 4, 6, 14, P_PLUM2);
            c_circle(x, y, 11, P_SAGE);
            c_circle(x - 4, y - 2, 7, P_MINT);
            c_rect(x - 6, y - 6, 4, 3, (Color){ 230, 240, 220, 200 });
        } else if (dec[i].type == 1) {
            c_rect(x - 1, y + 2, 2, 8, P_SAGE);
            c_circle(x, y, 4, P_PEACH);
            c_circle(x, y, 1.5f, P_BUTTER);
        } else {
            c_rect(x - 7, y - 3, 14, 10, P_LAVENDER);
            c_rect(x - 7, y - 3, 14, 3, P_CREAM);
        }
    }

    // Traffic ahead of the player first, then the player, then cars behind.
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < CARS; i++) {
            float y = PLAYER_Y - (cars[i].z - dist);
            if (pass == 0 && y >= PLAYER_Y) continue;
            if (pass == 1 && y < PLAYER_Y) continue;
            if (y < -40 || y > SCREEN_H + 40) continue;
            float x = road_cx(cars[i].z) + cars[i].lane * 70.0f;
            Color cols[4] = { P_PEACH, P_MINT, P_BUTTER, P_LAVENDER };
            draw_car(x, y, cols[i & 3], false);
        }
        if (pass == 0) {
            if (invuln <= 0 || ((int)(invuln * 18) & 1) == 0)
                draw_car(px, PLAYER_Y, P_ROSE, true);
            if (invuln > 0) c_rect_lines(px - 15, PLAYER_Y - 23, 30, 46, 2, (Color){ 255, 248, 238, 120 });
            for (int i = 0; i < 4; i++)
                c_rect(px - 8 + i * 5, PLAYER_Y + 23 + (i & 1) * 3, 3, 6, (Color){ 61, 47, 66, 80 });
        }
    }

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 130, 84, 260, 96, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 130, 84, 260, 96, 3, P_PLUM);
        c_text_center("WRECKED", SCREEN_W * 0.5f, 100, 24, P_ROSE);
        c_text_center(TextFormat("DISTANCE %d M", (int)dist), SCREEN_W * 0.5f, 138, 12, P_PLUM);
        c_text_center("R TO TRY AGAIN", SCREEN_W * 0.5f, 156, 8, P_PLUM2);
    }
}

const char *racer_kit_hud(void) {
    return TextFormat("DIST %d M   SPD %d   STAGE %d   LIVES %d",
                      (int)dist, (int)speed, stage(), lives);
}
