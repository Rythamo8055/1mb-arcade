#include "ironbloom_kit.h"
#include "threed.h"
#include <stdio.h>
#include <string.h>

typedef struct { float x, z, vx, vz, life; } Seed;

static T3Pack pack;
static Seed seeds[28];
static float px, pz, health, fire_cd, msg_t, intro_t, anim, hurt_t, boss_fire;
static int bulbs[3], over, won, score;
static char msg[72];
static struct { float x, z, t; int bulb; } beam;

static const float bulb_ang[3] = { 0.0f, T3_PI * 2.0f / 3.0f, T3_PI * 4.0f / 3.0f };

static void say(const char *s, float t) { snprintf(msg, sizeof msg, "%s", s); msg_t = t; }
static void ensure_pack(void) { t3_pack_load(&pack, 2); }

static void setup(void) {
    memset(seeds, 0, sizeof seeds);
    px = 0; pz = 7.5f; health = 100; fire_cd = 0; msg_t = 0; intro_t = 3.0f;
    anim = 0; hurt_t = 0; boss_fire = 1.0f; over = won = 0; score = 0;
    bulbs[0] = bulbs[1] = bulbs[2] = 4;
    memset(&beam, 0, sizeof beam);
    msg[0] = 0;
}

void ironbloom_kit_init(void) { setup(); }

static float bulb_x(int i) { return cosf(bulb_ang[i]) * 2.2f; }
static float bulb_z(int i) { return sinf(bulb_ang[i]) * 2.2f; }

static void shoot(void) {
    if (fire_cd > 0 || over || won) return;
    fire_cd = 0.24f;
    int best = -1;
    for (int i = 0; i < 3; i++) if (bulbs[i] > 0) { best = i; break; }
    if (best < 0) return;
    bulbs[best]--;
    score += 30;
    beam.x = bulb_x(best); beam.z = bulb_z(best); beam.t = 0.12f; beam.bulb = best;
    c_sfx(bulbs[best] == 0 ? SFX_LEVEL : SFX_HIT);
    if (bulbs[best] == 0) say("BULB PRUNED", 1.0f);
    if (bulbs[0] <= 0 && bulbs[1] <= 0 && bulbs[2] <= 0) {
        won = 1; score += 300; c_sfx(SFX_LEVEL);
    }
}

void ironbloom_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) ironbloom_kit_init();
        return;
    }
    if (in.restart) { ironbloom_kit_init(); return; }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.action || in.confirm) intro_t = 0;
        return;
    }
    anim += dt;
    if (msg_t > 0) msg_t -= dt;
    if (fire_cd > 0) fire_cd -= dt;
    if (hurt_t > 0) hurt_t -= dt;
    if (beam.t > 0) beam.t -= dt;

    float mx = (float)((in.right ? 1 : 0) - (in.left ? 1 : 0));
    float mz = (float)((in.down ? 1 : 0) - (in.up ? 1 : 0));
    px += mx * 3.2f * dt; pz += mz * 3.2f * dt;
    float d = sqrtf(px * px + pz * pz);
    if (d > 9) { px = px / d * 9; pz = pz / d * 9; }
    if (d < 3.0f) { px = px / (d + 0.01f) * 3.0f; pz = pz / (d + 0.01f) * 3.0f; }

    if (in.action || in.action_down) shoot();

    boss_fire -= dt;
    if (boss_fire <= 0) {
        int active = (bulbs[0] > 0) + (bulbs[1] > 0) + (bulbs[2] > 0);
        boss_fire = active > 0 ? 1.6f - (float)(3 - active) * 0.25f : 99.0f;
        for (int i = 0; i < 3; i++) if (bulbs[i] > 0) {
            float dx = px - bulb_x(i), dz = pz - bulb_z(i);
            float dd = sqrtf(dx * dx + dz * dz) + 0.01f;
            for (int j = 0; j < 28; j++) if (seeds[j].life <= 0) {
                seeds[j] = (Seed){ bulb_x(i), bulb_z(i), dx / dd * 3.2f, dz / dd * 3.2f, 4.0f };
                break;
            }
        }
    }
    for (int i = 0; i < 28; i++) if (seeds[i].life > 0) {
        Seed *s = &seeds[i];
        s->x += s->vx * dt; s->z += s->vz * dt; s->life -= dt;
        if (t3_dist2(s->x, s->z, px, pz) < 0.55f * 0.55f && hurt_t <= 0) {
            s->life = 0; health -= 12; hurt_t = 0.7f;
            c_shake(4); c_sfx(SFX_HIT);
        }
    }
    if (health <= 0) { health = 0; over = 1; c_sfx(SFX_GAME_OVER); }
}

void ironbloom_kit_draw(void) {
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, (Color){ 28, 22, 32, 255 },
                          (Color){ 56, 42, 50, 255 });
    Camera3D cam = { 0 };
    float cl = sqrtf(px * px + pz * pz) + 0.01f;
    cam.position = (Vector3){ px + px / cl * 5.0f, 3.7f, pz + pz / cl * 5.0f };
    cam.target = (Vector3){ 0, 1.2f, 0 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 62;
    cam.projection = CAMERA_PERSPECTIVE;

    ensure_pack();
    BeginMode3D(cam);
    t3_floor(pack.tex[0], 0, 0, 22, 22, 1.8f, WHITE);
    t3_grid(11, 2, (Color){ 80, 110, 82, 110 });
    DrawCircle3D((Vector3){ 0, 0.04f, 0 }, 9.5f, (Vector3){ 1, 0, 0 }, 90, P_ROSE);
    for (int i = 0; i < 4; i++) {
        float x = i & 1 ? 7.8f : -7.8f;
        float z = i & 2 ? 7.8f : -7.8f;
        t3_box(pack.tex[1], x, 0, z, 2.0f, 0.85f, 2.0f, 1.0f, WHITE);
        t3_box(pack.tex[3], x, 0.85f, z, 1.2f, 0.25f, 1.2f, 1.0f, WHITE);
        DrawSphere((Vector3){ x, 1.4f, z }, 0.55f, i & 1 ? P_SAGE : P_MINT);
    }
    t3_box(pack.tex[1], 0, 0, 0, 3.2f, 0.35f, 3.2f, 1.0f, WHITE);
    // Boss stem, leaves and core.
    DrawCylinder((Vector3){ 0, 0, 0 }, 0.55f, 0.9f, 2.9f, 8, P_SAGE);
    DrawCylinderWires((Vector3){ 0, 0, 0 }, 0.55f, 0.9f, 2.9f, 8, P_PLUM);
    DrawSphere((Vector3){ 0, 2.55f, 0 }, 0.75f, P_PEACH);
    DrawSphere((Vector3){ 0, 2.55f, -0.55f }, 0.25f, P_PLUM);
    for (int i = 0; i < 3; i++) {
        float bx = bulb_x(i), bz = bulb_z(i);
        Color c = bulbs[i] > 0 ? (i == 0 ? P_ROSE : i == 1 ? P_BUTTER : P_SKY) : P_PLUM2;
        DrawSphere((Vector3){ bx, 2.4f, bz }, 0.62f, c);
        DrawSphere((Vector3){ bx, 2.55f, bz }, 0.3f, bulbs[i] > 0 ? P_CREAM : P_PLUM);
        DrawCubeWires((Vector3){ bx, 2.4f, bz }, 1.25f, 1.25f, 1.25f, P_PLUM);
        for (int j = 0; j < 4; j++) {
            float a = bulb_ang[i] + j * 0.4f;
            DrawCube((Vector3){ bx + cosf(a) * 0.8f, 2.2f + j * 0.12f, bz + sinf(a) * 0.8f },
                     0.3f, 0.08f, 0.65f, c);
        }
    }
    for (int i = 0; i < 28; i++) if (seeds[i].life > 0)
        DrawSphere((Vector3){ seeds[i].x, 0.45f, seeds[i].z }, 0.2f, P_ROSE);
    // Pip-9.
    DrawCube((Vector3){ px, 0.65f, pz }, 0.8f, 0.7f, 0.65f, P_MINT);
    DrawSphere((Vector3){ px, 1.25f, pz }, 0.32f, P_CREAM);
    DrawSphere((Vector3){ px + 0.22f, 1.3f, pz - 0.12f }, 0.08f, P_ROSE);
    DrawCube((Vector3){ px - 0.55f, 0.72f, pz }, 0.32f, 0.45f, 0.3f, P_SKY);
    DrawCubeWires((Vector3){ px, 0.65f, pz }, 0.85f, 0.75f, 0.7f, P_PLUM);
    if (beam.t > 0) DrawLine3D((Vector3){ px, 1.2f, pz }, (Vector3){ beam.x, 2.4f, beam.z }, P_BUTTER);
    EndMode3D();

    t3_crosshair(P_CREAM);
    c_rect(0, 0, SCREEN_W, 30, (Color){ 24, 18, 26, 232 });
    c_rect(0, 30, SCREEN_W, 2, P_SAGE);
    c_text_scale("IRON BLOOM", 6, 10, 1, P_CREAM);
    c_text_scale("PIP-9 // REPAIR UNIT", 6, 20, 1, P_MINT);
    c_rect(180, 8, 100, 7, (Color){ 30, 24, 32, 255 });
    c_rect(180, 8, 100 * health / 100.0f, 7, health > 30 ? P_MINT : P_ROSE);
    c_text_scale(TextFormat("HP %d", (int)health), 288, 8, 1, P_CREAM);
    c_text_scale(TextFormat("BULBS %d/3", (bulbs[0] > 0) + (bulbs[1] > 0) + (bulbs[2] > 0)),
                 360, 10, 1, P_BUTTER);
    c_text_scale(TextFormat("SCORE %d", score), 360, 20, 1, P_PLUM2);

    if (msg_t > 0) {
        c_rect(120, 40, 240, 22, (Color){ 20, 16, 24, 220 });
        c_text_center(msg, 240, 47, 8, P_CREAM);
    }
    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 12, 8, 12, 242 });
        c_text_center("IRON BLOOM", 240, 72, 36, P_SAGE);
        c_text_center("PIP-9 // REPAIR UNIT", 240, 116, 12, P_CREAM);
        c_text_center("The garden woke up wrong. Prune the three bulbs.", 240, 144, 8, P_PLUM2);
        c_text_center("ARROWS MOVE   SPACE PRUNE", 240, 174, 8, P_BUTTER);
        c_text_center("ENTER BEGIN", 240, 202, 8, P_MINT);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 10, 8, 10, 230 });
        c_rect(90, 70, 300, 128, P_CREAM);
        c_rect_lines(90, 70, 300, 128, 3, P_PLUM);
        c_text_center(won ? "GARDEN QUIET" : "PIP-9 DOWN", 240, 88, 20, won ? P_SAGE : P_ROSE);
        c_text_center(won ? "The iron flower closes." : "The garden keeps growing.", 240, 118, 8, P_PLUM2);
        c_text_center(TextFormat("SCORE %d", score), 240, 142, 8, P_PLUM);
        c_text_center("R TO REPAIR", 240, 172, 8, P_PLUM2);
    }
}

const char *ironbloom_kit_hud(void) {
    return TextFormat("IRON BLOOM   HP %d   BULBS %d/3", (int)health,
                      (bulbs[0] > 0) + (bulbs[1] > 0) + (bulbs[2] > 0));
}
