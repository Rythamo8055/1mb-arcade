#include "gravityrun_kit.h"
#include "threed.h"
#include <stdio.h>
#include <string.h>

typedef struct { float x, y, z; int type; bool alive, hit; } Obs;

static T3Pack pack;
static Obs obs[32];
static float px, py, health, energy, speed, timer, dist, msg_t, intro_t, anim, fire_cd, hurt_t, spawn_cd;
static int over, won, score, cells;
static char msg[72];

static void say(const char *s, float t) { snprintf(msg, sizeof msg, "%s", s); msg_t = t; }
static void ensure_pack(void) { t3_pack_load(&pack, 1); }

static void setup(void) {
    memset(obs, 0, sizeof obs);
    px = py = 0; health = 100; energy = 100; speed = 11;
    timer = 75; dist = 0; msg_t = 0; intro_t = 2.8f; anim = 0; fire_cd = 0; hurt_t = 0;
    score = cells = 0; over = won = 0; msg[0] = 0; spawn_cd = 0;
}

void gravityrun_kit_init(void) { setup(); }

static void spawn(void) {
    for (int i = 0; i < 32; i++) if (!obs[i].alive) {
        Obs *o = &obs[i];
        memset(o, 0, sizeof *o);
        o->z = 34;
        o->type = (int)(core_rnd() % 10) == 0 ? 1 : (int)(core_rnd() % 7) == 0 ? 2 : 0;
        o->x = ((float)(core_rnd() % 560) / 100.0f) - 2.8f;
        o->y = ((float)(core_rnd() % 440) / 100.0f) - 2.2f;
        o->alive = true;
        return;
    }
}

static void shoot(void) {
    if (fire_cd > 0) return;
    if (energy < 5) { say("NO CHARGE", 0.6f); return; }
    energy -= 5;
    fire_cd = 0.22f;
    int best = -1; float bz = 30;
    for (int i = 0; i < 32; i++) if (obs[i].alive && obs[i].type != 1 && obs[i].z > 1) {
        if (fabsf(obs[i].x - px) < 1.0f && fabsf(obs[i].y - py) < 0.9f && obs[i].z < bz) {
            bz = obs[i].z; best = i;
        }
    }
    if (best >= 0) {
        obs[best].alive = false;
        score += 20;
        c_sfx(SFX_SCORE);
    } else c_sfx(SFX_TICK);
}

void gravityrun_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) gravityrun_kit_init();
        return;
    }
    if (in.restart) { gravityrun_kit_init(); return; }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.action || in.confirm) intro_t = 0;
        return;
    }
    anim += dt;
    if (msg_t > 0) msg_t -= dt;
    if (fire_cd > 0) fire_cd -= dt;
    if (hurt_t > 0) hurt_t -= dt;
    if (energy < 100) energy += 9 * dt;
    if (energy > 100) energy = 100;

    float sx = (float)((in.right ? 1 : 0) - (in.left ? 1 : 0));
    float sy = (float)((in.up ? 1 : 0) - (in.down ? 1 : 0));
    px = t3_clamp(px + sx * 4.2f * dt, -2.9f, 2.9f);
    py = t3_clamp(py + sy * 3.6f * dt, -2.4f, 2.4f);

    speed = 10.5f + (75 - timer) * 0.16f;
    dist += speed * dt;
    timer -= dt;
    if (timer <= 0) { timer = 0; won = 1; c_sfx(SFX_LEVEL); return; }

    if (in.action || in.action_down) shoot();

    float spawn_t = 0.72f - (75 - timer) * 0.003f;
    if (spawn_t < 0.34f) spawn_t = 0.34f;
    spawn_cd -= dt;
    if (spawn_cd <= 0) { spawn(); spawn_cd = spawn_t; }

    for (int i = 0; i < 32; i++) if (obs[i].alive) {
        Obs *o = &obs[i];
        o->z -= speed * dt;
        if (o->type == 2) o->x += sinf(anim * 2 + i) * dt * 0.9f;
        if (o->z < -2) { o->alive = false; continue; }
        if (o->z < 1.5f && o->z > -1.0f && !o->hit) {
            if (fabsf(o->x - px) < 0.82f && fabsf(o->y - py) < 0.82f) {
                o->hit = true;
                if (o->type == 1) {
                    o->alive = false; cells++; score += 30; energy += 20;
                    if (energy > 100) energy = 100;
                    c_sfx(SFX_COIN);
                } else {
                    o->alive = false;
                    health -= o->type == 2 ? 22 : 30;
                    hurt_t = 0.8f; c_shake(5); c_sfx(SFX_HIT);
                    say("HULL HIT", 1.0f);
                }
            }
        }
    }
    score = (int)(dist * 0.4f) + cells * 30;
    if (health <= 0) { health = 0; over = 1; c_sfx(SFX_GAME_OVER); }
}

static void draw_ring(float z, Color c) {
    DrawCube((Vector3){ 0, 2.55f, z }, 7.4f, 0.12f, 0.12f, c);
    DrawCube((Vector3){ 0, -2.55f, z }, 7.4f, 0.12f, 0.12f, c);
    DrawCube((Vector3){ -3.65f, 0, z }, 0.12f, 5.1f, 0.12f, c);
    DrawCube((Vector3){ 3.65f, 0, z }, 0.12f, 5.1f, 0.12f, c);
}

void gravityrun_kit_draw(void) {
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, (Color){ 16, 12, 30, 255 },
                          (Color){ 38, 24, 54, 255 });
    Camera3D cam = { 0 };
    cam.position = (Vector3){ px, py, 0 };
    cam.target = (Vector3){ px, py, 10 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 78;
    cam.projection = CAMERA_PERSPECTIVE;

    ensure_pack();
    BeginMode3D(cam);
    float off = fmodf(dist, 5.0f);
    for (int i = 0; i < 9; i++) {
        float z = 2 + i * 5 - off;
        if (z < 0) continue;
        Color panel = i & 1 ? (Color){ 26, 24, 48, 255 } : (Color){ 32, 26, 52, 255 };
        t3_box(pack.tex[1], -4.05f, -2.85f, z, 0.18f, 5.7f, 5.0f, 1.0f, WHITE);
        t3_box(pack.tex[1], 4.05f, -2.85f, z, 0.18f, 5.7f, 5.0f, 1.0f, WHITE);
        DrawCube((Vector3){ 0, -2.85f, z }, 8.1f, 0.18f, 5.0f, panel);
        DrawCube((Vector3){ 0, 2.85f, z }, 8.1f, 0.18f, 5.0f, panel);
        DrawLine3D((Vector3){ -3.8f, 2.65f, z }, (Vector3){ 3.8f, 2.65f, z }, (Color){ 88, 76, 112, 255 });
        DrawLine3D((Vector3){ -3.8f, -2.65f, z }, (Vector3){ 3.8f, -2.65f, z }, (Color){ 88, 76, 112, 255 });
        Color c = i & 1 ? (Color){ 96, 188, 194, 255 } : (Color){ 190, 150, 210, 255 };
        draw_ring(z, c);
        if (i == 0) {
            DrawCube((Vector3){ -4.2f, 0, z }, 0.08f, 5.4f, 0.08f, P_ROSE);
            DrawCube((Vector3){ 4.2f, 0, z }, 0.08f, 5.4f, 0.08f, P_ROSE);
        }
    }
    for (int i = 0; i < 32; i++) if (obs[i].alive) {
        Obs *o = &obs[i];
        if (o->z < -1 || o->z > 35) continue;
        if (o->type == 0) {
            t3_box(pack.tex[2], o->x - 0.575f, o->y - 0.575f, o->z, 1.15f, 1.15f, 1.15f,
                   1.0f, WHITE);
            DrawCubeWires((Vector3){ o->x, o->y, o->z }, 1.2f, 1.2f, 1.2f, P_CREAM);
        } else if (o->type == 1) {
            float p = 0.5f + sinf(anim * 5 + i) * 0.08f;
            DrawCube((Vector3){ o->x, o->y, o->z }, p, p, p, P_BUTTER);
            DrawCubeWires((Vector3){ o->x, o->y, o->z }, 0.7f, 0.7f, 0.7f, P_CREAM);
        } else {
            DrawCube((Vector3){ o->x, o->y, o->z }, 0.8f, 0.5f, 0.8f, P_SKY);
            DrawCubeWires((Vector3){ o->x, o->y, o->z }, 0.85f, 0.55f, 0.85f, P_PLUM);
            DrawSphere((Vector3){ o->x, o->y, o->z - 0.42f }, 0.12f, P_ROSE);
        }
    }
    // Speed streaks on the tunnel walls.
    for (int i = 0; i < 10; i++) {
        float z = fmodf(dist + i * 3.7f, 37.0f);
        if (z < 1) continue;
        DrawCube((Vector3){ -3.9f, 1.7f, z }, 0.05f, 0.7f, 0.05f, P_CREAM);
        DrawCube((Vector3){ 3.9f, -1.4f, z }, 0.05f, 0.7f, 0.05f, P_CREAM);
    }
    EndMode3D();

    t3_crosshair(P_BUTTER);
    c_rect(0, 0, SCREEN_W, 30, (Color){ 18, 12, 26, 232 });
    c_rect(0, 30, SCREEN_W, 2, P_SKY);
    c_text_scale("GRAVITY RUN", 6, 10, 1, P_CREAM);
    c_text_scale("KITE // COURIER", 6, 20, 1, P_BUTTER);
    c_rect(160, 8, 110, 7, (Color){ 30, 24, 34, 255 });
    c_rect(160, 8, 110 * health / 100.0f, 7, health > 30 ? P_MINT : P_ROSE);
    c_text_scale(TextFormat("HULL %d", (int)health), 278, 8, 1, P_CREAM);
    c_text_scale(TextFormat("CHARGE %d", (int)energy), 278, 19, 1, P_SKY);
    c_text_scale(TextFormat("TIME %d", (int)timer), 388, 10, 1, P_BUTTER);
    c_text_scale(TextFormat("SCORE %d", score), 388, 20, 1, P_PLUM2);
    c_text_scale("ARROWS STEER   SPACE FIRE", 6, 252, 1, P_PLUM2);

    if (msg_t > 0) {
        c_rect(130, 42, 220, 22, (Color){ 18, 12, 24, 220 });
        c_text_center(msg, 240, 49, 8, P_CREAM);
    }
    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 6, 14, 242 });
        c_text_center("GRAVITY RUN", 240, 72, 36, P_SKY);
        c_text_center("KITE // GRAVITY COURIER", 240, 116, 12, P_CREAM);
        c_text_center("Ride the old mass driver. Do not stop.", 240, 144, 8, P_PLUM2);
        c_text_center("ARROWS STEER   SPACE FIRE", 240, 174, 8, P_BUTTER);
        c_text_center("ENTER BEGIN", 240, 202, 8, P_MINT);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 6, 14, 230 });
        c_rect(90, 70, 300, 128, P_CREAM);
        c_rect_lines(90, 70, 300, 128, 3, P_PLUM);
        c_text_center(won ? "RUN COMPLETE" : "KITE LOST", 240, 88, 20, won ? P_SAGE : P_ROSE);
        c_text_center(won ? "The mass driver spits you out." : "The tunnel keeps going.", 240, 118, 8, P_PLUM2);
        c_text_center(TextFormat("DIST %d  CELLS %d  SCORE %d", (int)dist, cells, score), 240, 142, 8, P_PLUM);
        c_text_center("R TO RIDE AGAIN", 240, 172, 8, P_PLUM2);
    }
}

const char *gravityrun_kit_hud(void) {
    return TextFormat("GRAVITY RUN   HULL %d   TIME %d   SCORE %d", (int)health, (int)timer, score);
}
