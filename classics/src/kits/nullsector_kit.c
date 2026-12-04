#include "nullsector_kit.h"
#include "threed.h"
#include <stdio.h>
#include <string.h>

typedef struct { float x, z, hp, speed, fire, phase; int type; bool alive; } Foe;
typedef struct { float x, y, z, vx, vz, life; } Orb;
typedef struct { float x, z; int type; bool alive; } Pickup;

static T3Pack pack;
static Foe foes[14];
static Orb orbs[26];
static Pickup picks[8];

static float px, pz, yaw, health, ammo, fire_cd, wave_t, msg_t, intro_t, anim, hurt_t;
static int wave, phase, score, kills, over, won;
static char msg[80];
static struct { float x0, z0, x1, z1, t; } tracer;

static const float pillars[4][3] = { { -5, -5, 2.2f }, { 5, -5, 2.2f }, { -5, 5, 2.2f }, { 5, 5, 2.2f } };

static void say(const char *s, float t) { snprintf(msg, sizeof msg, "%s", s); msg_t = t; }
static void ensure_pack(void) { t3_pack_load(&pack, 0); }

static bool blocked(float x, float z) {
    if (x < -11 || x > 11 || z < -11 || z > 11) return true;
    for (int i = 0; i < 4; i++) {
        if (fabsf(x - pillars[i][0]) < pillars[i][2] * 0.5f + 0.45f &&
            fabsf(z - pillars[i][1]) < pillars[i][2] * 0.5f + 0.45f) return true;
    }
    return false;
}

static void spawn_foe(int type, float x, float z) {
    for (int i = 0; i < 14; i++) if (!foes[i].alive) {
        Foe *f = &foes[i];
        memset(f, 0, sizeof *f);
        f->x = x; f->z = z; f->type = type; f->alive = true;
        f->hp = type == 2 ? 4 : type == 1 ? 2 : 1;
        f->speed = type == 2 ? 0.85f : type == 1 ? 1.65f : 1.15f;
        f->fire = 0.8f + (float)(i % 5) * 0.3f;
        f->phase = (float)(i * 37 % 100) * 0.0628f;
        return;
    }
}

static void start_wave(int w) {
    wave = w;
    int n = 2 + w;
    for (int i = 0; i < n; i++) {
        int side = i & 3;
        float x = side == 0 ? -10 : side == 1 ? 10 : -8 + (float)(i * 3 % 16);
        float z = side == 2 ? -10 : side == 3 ? 10 : -8 + (float)(i * 5 % 16);
        spawn_foe(w >= 3 && i % 3 == 2 ? 2 : (i & 1) ? 1 : 0, x, z);
    }
    say(w == 1 ? "RELAY CONTACT" : "MORE OF THEM", 1.8f);
    c_sfx(w == 1 ? SFX_START : SFX_LEVEL);
}

static void add_pickup(float x, float z, int type) {
    for (int i = 0; i < 8; i++) if (!picks[i].alive) {
        picks[i] = (Pickup){ x, z, type, true };
        return;
    }
}

static void setup(void) {
    memset(foes, 0, sizeof foes);
    memset(orbs, 0, sizeof orbs);
    memset(picks, 0, sizeof picks);
    px = 0; pz = 8; yaw = -T3_PI * 0.5f;
    health = 100; ammo = 24;
    fire_cd = 0; wave = 0; phase = 0; score = 0; kills = 0;
    wave_t = 0; msg_t = 0; intro_t = 3.0f; anim = 0; hurt_t = 0;
    over = won = 0; msg[0] = 0; tracer.t = 0;
}

void nullsector_kit_init(void) { setup(); }

static void shoot(void) {
    if (fire_cd > 0 || ammo <= 0) { if (ammo <= 0) say("DRY CELL", 0.8f); return; }
    ammo--;
    fire_cd = 0.24f;
    int best = -1; float bd = 22.0f;
    for (int i = 0; i < 14; i++) if (foes[i].alive) {
        float dx = foes[i].x - px, dz = foes[i].z - pz;
        float d = sqrtf(dx * dx + dz * dz);
        if (d > 22) continue;
        float a = atan2f(dz, dx);
        if (fabsf(t3_angle_diff(a, yaw)) < 0.24f && d < bd) { bd = d; best = i; }
    }
    float tx = px + cosf(yaw) * (best >= 0 ? bd : 14);
    float tz = pz + sinf(yaw) * (best >= 0 ? bd : 14);
    tracer.x0 = px; tracer.z0 = pz; tracer.x1 = tx; tracer.z1 = tz; tracer.t = 0.10f;
    if (best >= 0) {
        foes[best].hp--;
        c_sfx(SFX_HIT);
        if (foes[best].hp <= 0) {
            foes[best].alive = false;
            kills++;
            score += foes[best].type == 2 ? 150 : foes[best].type == 1 ? 75 : 40;
            c_sfx(SFX_SCORE);
        }
    } else c_sfx(SFX_TICK);
}

void nullsector_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) nullsector_kit_init();
        return;
    }
    if (in.restart) { nullsector_kit_init(); return; }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.action || in.confirm) intro_t = 0;
        if (intro_t <= 0) { phase = 1; start_wave(1); }
        return;
    }
    anim += dt;
    if (msg_t > 0) msg_t -= dt;
    if (fire_cd > 0) fire_cd -= dt;
    if (hurt_t > 0) hurt_t -= dt;
    if (tracer.t > 0) tracer.t -= dt;

    yaw += ((in.right ? 1 : 0) - (in.left ? 1 : 0)) * 2.15f * dt;
    float fwd = (float)((in.up ? 1 : 0) - (in.down ? 1 : 0));
    float str = 0;
    if (IsKeyDown(KEY_Q)) str -= 1;
    if (IsKeyDown(KEY_E)) str += 1;
    float dx = (cosf(yaw) * fwd - sinf(yaw) * str) * 3.4f * dt;
    float dz = (sinf(yaw) * fwd + cosf(yaw) * str) * 3.4f * dt;
    if (!blocked(px + dx, pz)) px += dx;
    if (!blocked(px, pz + dz)) pz += dz;

    if (in.action || in.action_down) shoot();

    for (int i = 0; i < 14; i++) if (foes[i].alive) {
        Foe *f = &foes[i];
        float dx2 = px - f->x, dz2 = pz - f->z;
        float d = sqrtf(dx2 * dx2 + dz2 * dz2) + 0.001f;
        if (d > 3.2f) {
            float nx = f->x + dx2 / d * f->speed * dt;
            float nz = f->z + dz2 / d * f->speed * dt;
            if (!blocked(nx, f->z)) f->x = nx;
            if (!blocked(f->x, nz)) f->z = nz;
        } else if (d < 2.2f && hurt_t <= 0) {
            health -= 8; hurt_t = 0.65f; c_shake(3); c_sfx(SFX_HIT);
        }
        f->fire -= dt;
        if (f->fire <= 0 && d < 13) {
            f->fire = f->type == 2 ? 1.8f : 1.35f;
            for (int j = 0; j < 26; j++) if (orbs[j].life <= 0) {
                orbs[j] = (Orb){ f->x, 1.15f, f->z, dx2 / d * 3.6f, dz2 / d * 3.6f, 3.0f };
                break;
            }
        }
    }
    for (int i = 0; i < 26; i++) if (orbs[i].life > 0) {
        Orb *o = &orbs[i];
        o->x += o->vx * dt; o->z += o->vz * dt; o->life -= dt;
        if (o->x < -11 || o->x > 11 || o->z < -11 || o->z > 11) o->life = 0;
        if (t3_dist2(o->x, o->z, px, pz) < 0.55f * 0.55f) {
            o->life = 0;
            if (hurt_t <= 0) { health -= 10; hurt_t = 0.55f; c_shake(4); c_sfx(SFX_HIT); }
        }
    }
    for (int i = 0; i < 8; i++) if (picks[i].alive) {
        if (t3_dist2(picks[i].x, picks[i].z, px, pz) < 1.1f * 1.1f) {
            picks[i].alive = false;
            if (picks[i].type == 0) { health += 25; if (health > 100) health = 100; say("PATCHED", 0.8f); }
            else { ammo += 8; if (ammo > 48) ammo = 48; say("CELLS", 0.8f); }
            c_sfx(SFX_COIN);
        }
    }

    int alive = 0;
    for (int i = 0; i < 14; i++) if (foes[i].alive) alive++;
    if (phase == 1 && alive == 0) {
        if (wave >= 5) { won = 1; c_sfx(SFX_LEVEL); }
        else {
            phase = 2; wave_t = 2.2f;
            add_pickup(-4, 0, wave & 1); add_pickup(4, 0, (wave + 1) & 1);
            say("CLEAR. RELOAD.", 1.6f);
        }
    } else if (phase == 2) {
        wave_t -= dt;
        if (wave_t <= 0) { phase = 1; start_wave(wave + 1); }
    }
    if (health <= 0) { health = 0; over = 1; c_sfx(SFX_GAME_OVER); }
}

static void draw_foe(Foe *f) {
    float y = f->type == 1 ? 1.45f : f->type == 2 ? 0.85f : 0.75f;
    float s = f->type == 2 ? 1.0f : 0.7f;
    Color c = f->type == 2 ? P_ROSE : f->type == 1 ? P_SKY : P_PEACH;
    DrawCube((Vector3){ f->x, y, f->z }, s, s, s, c);
    DrawCubeWires((Vector3){ f->x, y, f->z }, s, s, s, P_PLUM);
    DrawCube((Vector3){ f->x, y + s * 0.5f, f->z }, s * 0.35f, s * 0.2f, s * 0.35f, P_PLUM2);
    DrawSphere((Vector3){ f->x + 0.18f, y + 0.08f, f->z - 0.2f }, 0.1f, P_ROSE);
    DrawSphere((Vector3){ f->x - 0.18f, y + 0.08f, f->z - 0.2f }, 0.1f, P_ROSE);
    float hp = f->hp / (f->type == 2 ? 4.0f : f->type == 1 ? 2.0f : 1.0f);
    DrawCube((Vector3){ f->x, y + 0.7f, f->z }, 0.7f * hp, 0.07f, 0.07f, P_MINT);
}

void nullsector_kit_draw(void) {
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, (Color){ 20, 16, 28, 255 }, (Color){ 34, 28, 42, 255 });

    Camera3D cam = { 0 };
    cam.position = (Vector3){ px, 1.55f, pz };
    cam.target = (Vector3){ px + cosf(yaw) * 6, 1.55f, pz + sinf(yaw) * 6 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 70;
    cam.projection = CAMERA_PERSPECTIVE;

    ensure_pack();
    BeginMode3D(cam);
    t3_floor(pack.tex[0], 0, 0, 23, 23, 1.6f, WHITE);
    t3_grid(11, 2, (Color){ 120, 116, 130, 110 });
    // Perimeter.
    t3_box(pack.tex[1], 0, 0, -11.4f, 23, 3.2f, 0.5f, 1.5f, WHITE);
    t3_box(pack.tex[1], 0, 0, 11.4f, 23, 3.2f, 0.5f, 1.5f, WHITE);
    t3_box(pack.tex[1], -11.4f, 0, 0, 0.5f, 3.2f, 23, 1.5f, WHITE);
    t3_box(pack.tex[1], 11.4f, 0, 0, 0.5f, 3.2f, 23, 1.5f, WHITE);
    DrawCubeWires((Vector3){ 0, 1.6f, -11.4f }, 23, 3.2f, 0.5f, P_PLUM);
    DrawCubeWires((Vector3){ 0, 1.6f, 11.4f }, 23, 3.2f, 0.5f, P_PLUM);
    for (int i = 0; i < 4; i++) {
        t3_box(pack.tex[2], pillars[i][0], 0, pillars[i][1], pillars[i][2], 3.2f,
               pillars[i][2], 1.0f, WHITE);
        DrawCubeWires((Vector3){ pillars[i][0], 1.6f, pillars[i][1] }, pillars[i][2], 3.2f,
                      pillars[i][2], P_BUTTER);
        DrawCube((Vector3){ pillars[i][0], 3.1f, pillars[i][1] }, pillars[i][2] + 0.2f, 0.1f,
                 pillars[i][2] + 0.2f, P_BUTTER);
    }
    // Neon strips.
    DrawCube((Vector3){ 0, 0.05f, -10.8f }, 20, 0.08f, 0.15f, P_ROSE);
    DrawCube((Vector3){ 0, 0.05f, 10.8f }, 20, 0.08f, 0.15f, P_MINT);
    for (int i = 0; i < 14; i++) if (foes[i].alive) draw_foe(&foes[i]);
    for (int i = 0; i < 26; i++) if (orbs[i].life > 0)
        DrawSphere((Vector3){ orbs[i].x, orbs[i].y, orbs[i].z }, 0.18f, P_ROSE);
    for (int i = 0; i < 8; i++) if (picks[i].alive) {
        float y = 0.5f + sinf(anim * 3 + i) * 0.15f;
        DrawCube((Vector3){ picks[i].x, y, picks[i].z }, 0.45f, 0.45f, 0.45f,
                 picks[i].type == 0 ? P_MINT : P_BUTTER);
        DrawCubeWires((Vector3){ picks[i].x, y, picks[i].z }, 0.5f, 0.5f, 0.5f, P_CREAM);
    }
    if (tracer.t > 0) DrawLine3D((Vector3){ tracer.x0, 1.35f, tracer.z0 },
                                 (Vector3){ tracer.x1, 1.35f, tracer.z1 }, P_BUTTER);
    EndMode3D();

    // Weapon overlay.
    c_rect(SCREEN_W - 92, SCREEN_H - 46, 58, 12, P_PLUM2);
    c_rect(SCREEN_W - 110, SCREEN_H - 40, 36, 8, P_PLUM);
    c_rect(SCREEN_W - 88, SCREEN_H - 50, 18, 6, P_SKY);
    c_rect(SCREEN_W - 80, SCREEN_H - 58, 4, 10, P_BUTTER);
    if (fire_cd > 0.16f) c_circle(SCREEN_W - 78, SCREEN_H - 62, 8, P_BUTTER);
    t3_crosshair(P_CREAM);

    c_rect(0, 0, SCREEN_W, 30, (Color){ 20, 16, 26, 232 });
    c_rect(0, 30, SCREEN_W, 2, P_ROSE);
    c_text_scale("NULL SECTOR", 6, 10, 1, P_CREAM);
    c_text_scale("VEX // SALVAGE RANGER", 6, 20, 1, P_BUTTER);
    c_rect(180, 8, 100, 7, (Color){ 34, 26, 34, 255 });
    c_rect(180, 8, 100 * health / 100.0f, 7, health > 30 ? P_MINT : P_ROSE);
    c_text_scale(TextFormat("HP %d", (int)health), 288, 8, 1, P_CREAM);
    c_text_scale(TextFormat("CELLS %d", (int)ammo), 288, 19, 1, P_BUTTER);
    c_text_scale(TextFormat("WAVE %d/5", wave), 384, 10, 1, P_ROSE);
    c_text_scale(TextFormat("SCORE %d", score), 384, 20, 1, P_PLUM2);

    if (msg_t > 0) {
        c_rect(130, 40, 220, 22, (Color){ 20, 16, 24, 220 });
        c_text_center(msg, 240, 47, 8, P_CREAM);
    }
    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 6, 12, 242 });
        c_text_center("NULL SECTOR", 240, 72, 36, P_ROSE);
        c_text_center("VEX // SALVAGE RANGER", 240, 116, 12, P_CREAM);
        c_text_center("The relay is still screaming. Clear five waves.", 240, 144, 8, P_PLUM2);
        c_text_center("WASD MOVE   ARROWS TURN   Q/E STRAFE   SPACE FIRE", 240, 178, 8, P_BUTTER);
        c_text_center("ENTER BEGIN", 240, 202, 8, P_MINT);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 6, 12, 230 });
        c_rect(90, 70, 300, 128, P_CREAM);
        c_rect_lines(90, 70, 300, 128, 3, P_PLUM);
        c_text_center(won ? "RELAY SECURED" : "VEX DOWN", 240, 88, 20, won ? P_SAGE : P_ROSE);
        c_text_center(won ? "The sector goes quiet." : "The signal keeps screaming.", 240, 118, 8, P_PLUM2);
        c_text_center(TextFormat("SCORE %d  KILLS %d", score, kills), 240, 142, 8, P_PLUM);
        c_text_center("R TO REDEPLOY", 240, 172, 8, P_PLUM2);
    }
}

const char *nullsector_kit_hud(void) {
    return TextFormat("NULL SECTOR   HP %d   CELLS %d   WAVE %d/5", (int)health, (int)ammo, wave);
}
