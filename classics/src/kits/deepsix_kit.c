#include "deepsix_kit.h"
#include "threed.h"
#include <stdio.h>
#include <string.h>

static const float core_x[3] = { -7.2f, 7.2f, 0.0f };
static const float core_z[3] = { -5.6f, 1.8f, -7.2f };
static const float air_x[3] = { -7.8f, 7.8f, 5.0f };
static const float air_z[3] = { 7.8f, -7.8f, 8.0f };

static T3Pack pack;
static int core_got[3], air_used[3];
static float px, pz, yaw, oxygen, msg_t, intro_t, anim, hurt_t, sent_x, sent_z, sent_a;
static int over, won, cores;
static char msg[72];

static void say(const char *s, float t) { snprintf(msg, sizeof msg, "%s", s); msg_t = t; }
static void ensure_pack(void) { t3_pack_load(&pack, 3); }

static bool blocked(float x, float z) {
    if (x < -9.2f || x > 9.2f || z < -9.2f || z > 9.2f) return true;
    // Interior bulkheads with clear door gaps.
    if (z > -2.2f && z < -1.4f && (x < -3.0f || (x > -0.8f && x < 0.8f) || x > 3.0f)) return true;
    if (z > 3.4f && z < 4.2f && (x < -3.0f || x > 3.0f)) return true;
    return false;
}

static void setup(void) {
    memset(core_got, 0, sizeof core_got);
    memset(air_used, 0, sizeof air_used);
    px = 0; pz = 8; yaw = -T3_PI * 0.5f; oxygen = 100;
    msg_t = 0; intro_t = 3.0f; anim = 0; hurt_t = 0;
    over = won = 0; cores = 0; msg[0] = 0;
    sent_x = 5.5f; sent_z = -1.5f; sent_a = 0;
}

void deepsix_kit_init(void) { setup(); }

void deepsix_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) deepsix_kit_init();
        return;
    }
    if (in.restart) { deepsix_kit_init(); return; }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.action || in.confirm) intro_t = 0;
        return;
    }
    anim += dt;
    if (msg_t > 0) msg_t -= dt;
    if (hurt_t > 0) hurt_t -= dt;
    oxygen -= 1.25f * dt;
    if (oxygen <= 0) { oxygen = 0; over = 1; c_sfx(SFX_GAME_OVER); return; }

    yaw += ((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 2.05f * dt;
    float fwd = (float)((in.up ? 1 : 0) - (in.down ? 1 : 0));
    float str = 0;
    if (IsKeyDown(KEY_Q)) str -= 1;
    if (IsKeyDown(KEY_E)) str += 1;
    float dx = (cosf(yaw) * fwd - sinf(yaw) * str) * 2.9f * dt;
    float dz = (sinf(yaw) * fwd + cosf(yaw) * str) * 2.9f * dt;
    if (!blocked(px + dx, pz)) px += dx;
    if (!blocked(px, pz + dz)) pz += dz;

    for (int i = 0; i < 3; i++) if (!core_got[i] && t3_dist2(px, pz, core_x[i], core_z[i]) < 1.25f * 1.25f) {
        core_got[i] = 1; cores++;
        oxygen += 10; if (oxygen > 100) oxygen = 100;
        say(cores == 1 ? "CORE ONE. THE STATION SHIVERS." :
            cores == 2 ? "CORE TWO. SOMETHING MOVED." : "THREE. THE EXIT IS OPEN.", 2.2f);
        c_sfx(SFX_COIN);
    }
    for (int i = 0; i < 3; i++) if (!air_used[i] && t3_dist2(px, pz, air_x[i], air_z[i]) < 1.3f * 1.3f) {
        air_used[i] = 1; oxygen += 32; if (oxygen > 100) oxygen = 100;
        say("AIR POCKET", 1.0f); c_sfx(SFX_COIN);
    }

    sent_a += dt * 0.55f;
    sent_x = cosf(sent_a) * 5.4f;
    sent_z = -1.5f + sinf(sent_a) * 4.2f;
    if (t3_dist2(px, pz, sent_x, sent_z) < 1.9f * 1.9f && hurt_t <= 0) {
        oxygen -= 12; hurt_t = 0.85f;
        px += (px - sent_x) * 0.35f; pz += (pz - sent_z) * 0.35f;
        c_shake(4); c_sfx(SFX_HIT); say("SENTRY TOUCH", 1.0f);
    }

    if (cores == 3 && px < 2.2f && px > -2.2f && pz < -8.0f) {
        won = 1; c_sfx(SFX_LEVEL);
    } else if (cores < 3 && pz < -8.0f) {
        say("THE EXIT NEEDS THREE CORES", 1.3f);
    }
}

void deepsix_kit_draw(void) {
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, (Color){ 6, 18, 24, 255 },
                          (Color){ 12, 34, 38, 255 });
    Camera3D cam = { 0 };
    cam.position = (Vector3){ px, 1.55f, pz };
    cam.target = (Vector3){ px + cosf(yaw) * 6, 1.4f, pz + sinf(yaw) * 6 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 72;
    cam.projection = CAMERA_PERSPECTIVE;

    ensure_pack();
    BeginMode3D(cam);
    t3_floor(pack.tex[0], 0, 0, 20, 20, 1.5f, WHITE);
    t3_grid(10, 2, (Color){ 52, 112, 116, 80 });
    // Bulkheads and perimeter.
    t3_box(pack.tex[1], 0, 0, -9.7f, 20, 3.4f, 0.5f, 1.5f, WHITE);
    t3_box(pack.tex[1], 0, 0, 9.7f, 20, 3.4f, 0.5f, 1.5f, WHITE);
    t3_box(pack.tex[1], -9.7f, 0, 0, 0.5f, 3.4f, 20, 1.5f, WHITE);
    t3_box(pack.tex[1], 9.7f, 0, 0, 0.5f, 3.4f, 20, 1.5f, WHITE);
    t3_box(pack.tex[1], 0, 0, -1.8f, 7, 3.4f, 0.45f, 1.2f, WHITE);
    t3_box(pack.tex[1], 0, 0, 3.8f, 6, 3.4f, 0.45f, 1.2f, WHITE);
    DrawCube((Vector3){ 0, 2.6f, -2.05f }, 7, 0.08f, 0.06f, P_MINT);
    DrawCube((Vector3){ 0, 2.6f, 4.05f }, 6, 0.08f, 0.06f, P_MINT);
    for (int i = 0; i < 4; i++) {
        DrawCube((Vector3){ -3.0f + i * 2.0f, 0.5f, -2.05f }, 0.05f, 0.6f, 0.05f, P_BUTTER);
        DrawCube((Vector3){ -3.0f + i * 2.0f, 0.5f, 4.05f }, 0.05f, 0.6f, 0.05f, P_BUTTER);
    }
    for (int i = 0; i < 4; i++) {
        float x = i & 1 ? 6.8f : -6.8f;
        float z = i & 2 ? 6.8f : -6.8f;
        DrawCylinder((Vector3){ x, 0, z }, 0.35f, 0.35f, 3.2f, 8, (Color){ 38, 72, 76, 255 });
        DrawCylinderWires((Vector3){ x, 0, z }, 0.35f, 0.35f, 3.2f, 8, P_SKY);
        DrawSphere((Vector3){ x, 3.2f, z }, 0.2f, P_MINT);
    }
    for (int i = 0; i < 3; i++) {
        if (!core_got[i]) {
            float y = 0.8f + sinf(anim * 2.2f + i) * 0.15f;
            DrawSphere((Vector3){ core_x[i], y, core_z[i] }, 0.45f, P_BUTTER);
            DrawSphereWires((Vector3){ core_x[i], y, core_z[i] }, 0.55f, 6, 8, P_CREAM);
            DrawCube((Vector3){ core_x[i], 0.15f, core_z[i] }, 0.8f, 0.08f, 0.8f, P_MINT);
        }
        if (!air_used[i]) {
            for (int b = 0; b < 3; b++)
                DrawSphere((Vector3){ air_x[i] + sinf(anim + b) * 0.2f, 0.7f + b * 0.45f,
                                      air_z[i] + cosf(anim * 1.3f + b) * 0.2f }, 0.12f, P_SKY);
        }
    }
    // Sentry.
    DrawSphere((Vector3){ sent_x, 1.6f, sent_z }, 0.55f, P_ROSE);
    DrawCubeWires((Vector3){ sent_x, 1.6f, sent_z }, 1.1f, 1.1f, 1.1f, P_CREAM);
    DrawSphere((Vector3){ sent_x, 1.6f, sent_z - 0.5f }, 0.17f, P_BUTTER);
    DrawCube((Vector3){ sent_x, 0.25f, sent_z }, 0.9f, 0.12f, 0.9f, P_PLUM);
    // Exit.
    if (cores == 3) {
        DrawCube((Vector3){ 0, 1.2f, -9.2f }, 2.2f, 2.4f, 0.25f, P_MINT);
        DrawCubeWires((Vector3){ 0, 1.2f, -9.2f }, 2.3f, 2.5f, 0.3f, P_CREAM);
    } else {
        DrawCube((Vector3){ 0, 1.2f, -9.2f }, 2.2f, 2.4f, 0.25f, P_PLUM2);
    }
    // Pipework.
    for (int i = 0; i < 6; i++) {
        float x = -8 + i * 3.2f;
        DrawCylinder((Vector3){ x, 2.9f, -6.0f }, 0.1f, 0.1f, 3.4f, 6, P_SKY);
        DrawCylinderEx((Vector3){ x, 2.9f, -6.0f }, (Vector3){ x + 2.0f, 2.9f, -6.0f },
                       0.1f, 0.1f, 6, P_SKY);
    }
    EndMode3D();

    t3_crosshair(P_SKY);
    c_rect(0, 0, SCREEN_W, 30, (Color){ 8, 20, 24, 235 });
    c_rect(0, 30, SCREEN_W, 2, P_SKY);
    c_text_scale("DEEP SIX", 6, 10, 1, P_CREAM);
    c_text_scale("NIX // SALVAGE DIVER", 6, 20, 1, P_SKY);
    c_rect(180, 8, 120, 7, (Color){ 16, 32, 36, 255 });
    c_rect(180, 8, 120 * oxygen / 100.0f, 7, oxygen > 30 ? P_SKY : P_ROSE);
    c_text_scale(TextFormat("O2 %d", (int)oxygen), 308, 8, 1, P_CREAM);
    c_text_scale(TextFormat("CORES %d/3", cores), 394, 10, 1, P_BUTTER);
    c_text_scale("WASD MOVE   ARROWS TURN   Q/E STRAFE", 6, 252, 1, P_PLUM2);

    if (msg_t > 0) {
        c_rect(120, 40, 240, 22, (Color){ 8, 20, 24, 225 });
        c_text_center(msg, 240, 47, 8, P_CREAM);
    }
    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 4, 10, 14, 245 });
        c_text_center("DEEP SIX", 240, 72, 40, P_SKY);
        c_text_center("NIX // SALVAGE DIVER", 240, 118, 12, P_CREAM);
        c_text_center("Three cores. One exit. The station is still breathing.", 240, 146, 8, P_PLUM2);
        c_text_center("WASD MOVE   ARROWS TURN   Q/E STRAFE", 240, 176, 8, P_BUTTER);
        c_text_center("ENTER DIVE", 240, 202, 8, P_MINT);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 4, 10, 14, 232 });
        c_rect(90, 70, 300, 128, P_CREAM);
        c_rect_lines(90, 70, 300, 128, 3, P_PLUM);
        c_text_center(won ? "SURFACED" : "OUT OF AIR", 240, 88, 20, won ? P_SAGE : P_ROSE);
        c_text_center(won ? "The station lets you go." : "The dark keeps the rest.", 240, 118, 8, P_PLUM2);
        c_text_center(TextFormat("CORES %d/3  O2 %d", cores, (int)oxygen), 240, 142, 8, P_PLUM);
        c_text_center("R TO DIVE AGAIN", 240, 172, 8, P_PLUM2);
    }
}

const char *deepsix_kit_hud(void) {
    return TextFormat("DEEP SIX   O2 %d   CORES %d/3", (int)oxygen, cores);
}
