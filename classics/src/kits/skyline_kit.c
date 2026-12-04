#include "skyline_kit.h"
#include "threed.h"
#include <stdio.h>
#include <string.h>

typedef struct { float x0, x1, z0, z1, y; } Roof;
typedef struct { float x, y, z, a, r; } Drone;
typedef struct { float x, y, z; bool got; int roof; } Shard;

static const Roof roofs[3] = {
    { -9.0f, -3.0f, -9.0f, 9.0f, 2.0f },
    { -2.0f, 4.0f, -9.0f, 9.0f, 3.0f },
    { 5.0f, 10.0f, -9.0f, 9.0f, 4.0f }
};
static T3Pack pack;
static Shard shards[3];
static Drone drones[3];
static float px, pz, py, vy, health, timer, msg_t, intro_t, anim, hurt_t, safe_x, safe_z, safe_y;
static int on_ground, shards_got, over, won;
static char msg[72];

static void say(const char *s, float t) { snprintf(msg, sizeof msg, "%s", s); msg_t = t; }
static void ensure_pack(void) { t3_pack_load(&pack, 4); }

static float roof_at(float x, float z) {
    for (int i = 0; i < 3; i++) if (x > roofs[i].x0 && x < roofs[i].x1 && z > roofs[i].z0 && z < roofs[i].z1)
        return roofs[i].y;
    return -100;
}

static void setup(void) {
    px = -6; pz = 7.5f; py = 2.0f; vy = 0; on_ground = 1;
    safe_x = px; safe_z = pz; safe_y = py;
    health = 100; timer = 85; msg_t = 0; intro_t = 3.0f; anim = 0; hurt_t = 0;
    shards_got = 0; over = won = 0; msg[0] = 0;
    shards[0] = (Shard){ -6, 2.9f, -5.5f, false, 0 };
    shards[1] = (Shard){ 1, 3.9f, 1.0f, false, 1 };
    shards[2] = (Shard){ 8, 4.9f, 4.0f, false, 2 };
    drones[0] = (Drone){ -4, 4.0f, 2, 0, 3.5f };
    drones[1] = (Drone){ 2, 5.0f, -4, 2, 3.0f };
    drones[2] = (Drone){ 7, 6.0f, 0, 4, 3.0f };
}

void skyline_kit_init(void) { setup(); }

static void fall(void) {
    if (hurt_t > 0) return;
    health -= 22; hurt_t = 1.0f;
    c_shake(5); c_sfx(SFX_HIT);
    px = safe_x; pz = safe_z; py = safe_y; vy = 0; on_ground = 1;
    say("CAUGHT THE LEDGE", 1.2f);
    if (health <= 0) { health = 0; over = 1; c_sfx(SFX_GAME_OVER); }
}

void skyline_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) skyline_kit_init();
        return;
    }
    if (in.restart) { skyline_kit_init(); return; }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.action || in.confirm) intro_t = 0;
        return;
    }
    anim += dt;
    if (msg_t > 0) msg_t -= dt;
    if (hurt_t > 0) hurt_t -= dt;
    timer -= dt;
    if (timer <= 0) { timer = 0; over = 1; c_sfx(SFX_GAME_OVER); return; }

    float mx = (float)((in.right ? 1 : 0) - (in.left ? 1 : 0));
    float mz = (float)((in.down ? 1 : 0) - (in.up ? 1 : 0));
    float sp = on_ground ? 4.4f : 4.8f;
    float nx = px + mx * sp * dt;
    float nz = pz + mz * sp * dt;
    if (nx > -10.5f && nx < 10.5f) px = nx;
    if (nz > -10.5f && nz < 10.5f) pz = nz;

    if (on_ground && (in.action || in.up_pressed)) {
        vy = 5.2f; on_ground = 0; c_sfx(SFX_TICK);
    }
    float g = 10.5f;
    if (!on_ground && in.action_down && vy < 0) g = 2.0f;
    vy -= g * dt;
    py += vy * dt;

    float ry = roof_at(px, pz);
    if (on_ground) {
        if (ry < -50) { on_ground = 0; vy = 0; }
        else { py = ry; vy = 0; safe_x = px; safe_z = pz; safe_y = ry; }
    } else if (vy <= 0 && ry > -50 && py <= ry + 0.05f) {
        py = ry; vy = 0; on_ground = 1;
        safe_x = px; safe_z = pz; safe_y = ry;
        c_sfx(SFX_TICK);
    }
    if (py < 0.2f) fall();

    for (int i = 0; i < 3; i++) if (!shards[i].got) {
        float d2 = (px - shards[i].x) * (px - shards[i].x) +
                   (pz - shards[i].z) * (pz - shards[i].z) +
                   (py + 0.8f - shards[i].y) * (py + 0.8f - shards[i].y);
        if (d2 < 1.5f * 1.5f) {
            shards[i].got = true; shards_got++;
            say(shards_got == 1 ? "SHARD ONE. KEEP MOVING." :
                shards_got == 2 ? "SHARD TWO. THEY SAW YOU." : "THREE. GET TO THE PAD.", 2.0f);
            c_sfx(SFX_COIN);
        }
    }

    for (int i = 0; i < 3; i++) {
        Drone *d = &drones[i];
        d->a += dt * 0.7f;
        d->x = (i == 0 ? -4 : i == 1 ? 2 : 7) + cosf(d->a) * d->r;
        d->z = (i == 0 ? 2 : i == 1 ? -4 : 0) + sinf(d->a * 1.2f) * d->r;
        float dx = px - d->x, dz = pz - d->z, dy = py + 1.0f - d->y;
        if (dx * dx + dz * dz + dy * dy < 1.45f * 1.45f && hurt_t <= 0) {
            health -= 16; hurt_t = 1.0f; c_shake(4); c_sfx(SFX_HIT);
            px += dx * 0.8f; pz += dz * 0.8f;
        }
    }

    if (shards_got >= 3 && px > 6.8f && pz < -7.0f && py > 3.5f) {
        won = 1; c_sfx(SFX_LEVEL);
    } else if (shards_got >= 3 && py > 3.5f && px > 5 && pz < -6.5f) {
        // extraction pad is visible even if the player is not quite centered
    }
}

void skyline_kit_draw(void) {
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, (Color){ 12, 16, 34, 255 },
                          (Color){ 54, 38, 58, 255 });
    c_circle(404, 42, 18, P_BUTTER);
    Camera3D cam = { 0 };
    cam.position = (Vector3){ px, py + 3.4f, pz + 6.0f };
    cam.target = (Vector3){ px, py + 1.0f, pz - 2.0f };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 66;
    cam.projection = CAMERA_PERSPECTIVE;

    ensure_pack();
    BeginMode3D(cam);
    // Distant city blocks.
    for (int i = 0; i < 12; i++) {
        float x = -18 + i * 3.4f;
        float h = 4 + (i * 7 % 9);
        t3_box(pack.tex[1], x, -3, -16, 2.8f, h, 3.0f, 1.6f, WHITE);
        for (int w = 0; w < 4; w++) {
            if ((i + w) % 3 == 0)
                DrawCube((Vector3){ x - 0.8f + w * 0.6f, h * 0.35f, -14.45f },
                         0.25f, 0.3f, 0.05f, w & 1 ? P_BUTTER : P_SKY);
        }
    }
    // Rooftops.
    for (int i = 0; i < 3; i++) {
        const Roof *r = &roofs[i];
        float w = r->x1 - r->x0, d = r->z1 - r->z0;
        t3_box(pack.tex[3], (r->x0 + r->x1) * 0.5f, r->y - 0.6f, (r->z0 + r->z1) * 0.5f,
               w, 0.6f, d, 1.5f, WHITE);
        t3_box(pack.tex[0], (r->x0 + r->x1) * 0.5f, r->y - 0.06f, (r->z0 + r->z1) * 0.5f,
               w - 0.2f, 0.06f, d - 0.2f, 1.4f, WHITE);
        DrawCubeWires((Vector3){ (r->x0 + r->x1) * 0.5f, r->y - 0.3f, (r->z0 + r->z1) * 0.5f },
                      w, 0.6f, d, P_PLUM);
        DrawLine3D((Vector3){ r->x0 + 0.2f, r->y + 0.06f, r->z0 + 0.2f },
                   (Vector3){ r->x1 - 0.2f, r->y + 0.06f, r->z0 + 0.2f }, P_BUTTER);
        DrawLine3D((Vector3){ r->x0 + 0.2f, r->y + 0.06f, r->z1 - 0.2f },
                   (Vector3){ r->x1 - 0.2f, r->y + 0.06f, r->z1 - 0.2f }, P_BUTTER);
        // AC units and vents.
        for (int j = 0; j < 3; j++) {
            float ax = r->x0 + 1.0f + (float)(j * 2 % (int)w);
            float az = r->z0 + 1.4f + (float)(j * 3 % (int)d);
            t3_box(pack.tex[2], ax - 0.45f, r->y, az - 0.45f, 0.9f, 0.7f, 0.9f, 0.9f, WHITE);
            DrawCubeWires((Vector3){ ax, r->y + 0.35f, az }, 0.9f, 0.7f, 0.9f, P_CREAM);
        }
        // Rooftop door.
        DrawCube((Vector3){ r->x1 - 1.0f, r->y + 0.8f, r->z0 + 1.4f }, 1.2f, 1.6f, 1.2f, P_PLUM2);
        DrawCube((Vector3){ r->x1 - 1.0f, r->y + 0.8f, r->z0 + 0.78f }, 0.7f, 1.2f, 0.05f, P_SKY);
    }
    for (int i = 0; i < 3; i++) if (!shards[i].got) {
        float y = shards[i].y + sinf(anim * 2.4f + i) * 0.15f;
        DrawCube((Vector3){ shards[i].x, y, shards[i].z }, 0.4f, 0.5f, 0.4f, P_BUTTER);
        DrawCubeWires((Vector3){ shards[i].x, y, shards[i].z }, 0.55f, 0.65f, 0.55f, P_CREAM);
        DrawCube((Vector3){ shards[i].x, y + 0.5f, shards[i].z }, 0.12f, 0.5f, 0.12f, P_ROSE);
    }
    // Extraction pad.
    DrawCube((Vector3){ 8, 4.05f, -8 }, 2.2f, 0.08f, 2.2f, shards_got >= 3 ? P_MINT : P_PLUM2);
    DrawCubeWires((Vector3){ 8, 4.1f, -8 }, 2.2f, 0.1f, 2.2f, P_CREAM);
    // Drones.
    for (int i = 0; i < 3; i++) {
        Drone *d = &drones[i];
        DrawCube((Vector3){ d->x, d->y, d->z }, 0.65f, 0.35f, 0.65f, P_ROSE);
        DrawCubeWires((Vector3){ d->x, d->y, d->z }, 0.7f, 0.4f, 0.7f, P_CREAM);
        DrawSphere((Vector3){ d->x, d->y - 0.1f, d->z - 0.36f }, 0.1f, P_BUTTER);
        DrawLine3D((Vector3){ d->x, d->y - 0.15f, d->z }, (Vector3){ d->x, 0.1f, d->z },
                   (Color){ 226, 142, 150, 60 });
    }
    // Rook.
    DrawCube((Vector3){ px, py + 0.55f, pz }, 0.7f, 0.8f, 0.65f, P_MINT);
    DrawSphere((Vector3){ px, py + 1.15f, pz }, 0.3f, P_CREAM);
    DrawCube((Vector3){ px + 0.18f, py + 1.2f, pz - 0.2f }, 0.08f, 0.06f, 0.06f, P_PLUM);
    DrawCube((Vector3){ px - 0.55f, py + 0.62f, pz }, 0.35f, 0.5f, 0.25f, P_ROSE);
    DrawCube((Vector3){ px + 0.55f, py + 0.62f, pz }, 0.35f, 0.5f, 0.25f, P_ROSE);
    if (!on_ground) {
        DrawTriangle3D((Vector3){ px - 0.4f, py + 1.1f, pz + 0.2f },
                       (Vector3){ px + 0.4f, py + 1.1f, pz + 0.2f },
                       (Vector3){ px, py + 1.4f, pz + 0.8f }, P_SKY);
    }
    EndMode3D();

    c_rect(0, 0, SCREEN_W, 30, (Color){ 16, 14, 28, 235 });
    c_rect(0, 30, SCREEN_W, 2, P_BUTTER);
    c_text_scale("SKYLINE HEIST", 6, 10, 1, P_CREAM);
    c_text_scale("ROOK // ROOFTOP COURIER", 6, 20, 1, P_ROSE);
    c_rect(200, 8, 100, 7, (Color){ 28, 22, 34, 255 });
    c_rect(200, 8, 100 * health / 100.0f, 7, health > 30 ? P_MINT : P_ROSE);
    c_text_scale(TextFormat("HP %d", (int)health), 308, 8, 1, P_CREAM);
    c_text_scale(TextFormat("TIME %d", (int)timer), 388, 10, 1, P_BUTTER);
    c_text_scale(TextFormat("SHARDS %d/3", shards_got), 388, 20, 1, P_MINT);
    c_text_scale("ARROWS MOVE   SPACE JUMP / GLIDE", 6, 252, 1, P_PLUM2);

    if (msg_t > 0) {
        c_rect(120, 40, 240, 22, (Color){ 14, 12, 24, 225 });
        c_text_center(msg, 240, 47, 8, P_CREAM);
    }
    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 10, 8, 20, 242 });
        c_text_center("SKYLINE HEIST", 240, 72, 32, P_BUTTER);
        c_text_center("ROOK // ROOFTOP COURIER", 240, 114, 12, P_CREAM);
        c_text_center("Three shards. One pad. The drones are awake.", 240, 142, 8, P_PLUM2);
        c_text_center("ARROWS MOVE   SPACE JUMP / GLIDE", 240, 174, 8, P_BUTTER);
        c_text_center("ENTER RUN", 240, 202, 8, P_MINT);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 10, 8, 18, 232 });
        c_rect(90, 70, 300, 128, P_CREAM);
        c_rect_lines(90, 70, 300, 128, 3, P_PLUM);
        c_text_center(won ? "EXTRACTED" : "THE ROOF WINS", 240, 88, 20, won ? P_SAGE : P_ROSE);
        c_text_center(won ? "Rook disappears into the skyline." : "The drones keep circling.", 240, 118, 8, P_PLUM2);
        c_text_center(TextFormat("SHARDS %d/3  TIME %d", shards_got, (int)timer), 240, 142, 8, P_PLUM);
        c_text_center("R TO RUN AGAIN", 240, 172, 8, P_PLUM2);
    }
}

const char *skyline_kit_hud(void) {
    return TextFormat("SKYLINE HEIST   HP %d   SHARDS %d/3", (int)health, shards_got);
}
