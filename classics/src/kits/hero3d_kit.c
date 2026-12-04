#include "hero3d_kit.h"
#include "threed.h"
#include <string.h>

typedef struct { float x, z, vx, vz, life; } HBolt;
typedef struct { float x, z, a, cx, cz, r; } HDrone;

static T3Pack pack;
static HBolt bolts[8];
static HDrone drones[3];

static int mode, over, won, bulbs[3], carried, delivered, seeds_got, nodes;
static int seed_got[5], node_got[3], rover_hp, enemy_hp, slash_i, towing;
static float px, pz, py, vy, face, health, timer, atk_cd, hurt_t, intro_t, anim, fx_t;
static float boss_fire, rover_x, rover_z, enemy_x, enemy_z, enemy_fire, enemy_dash_t;

static const float pad_xs[3] = { 7.2f, 7.4f, -6.8f };
static const float pad_zs[3] = { 6.2f, -6.6f, -7.2f };
static const float seed_xs[5] = { -6.0f, 5.2f, -7.2f, 6.2f, 0.0f };
static const float seed_zs[5] = { -5.4f, -6.2f, 3.2f, 4.4f, -0.5f };
static const float node_xs[3] = { -5.5f, 7.0f, -6.2f };
static const float node_zs[3] = { 5.8f, -1.0f, -7.8f };

static const char *const titles[5] = {
    "MOSS KNIGHT", "TIN COURIER", "DUNE TOW", "CROWN OF RUST", "ORCHARD 9"
};
static const char *const roles[5] = {
    "SIR BRIAR // MOSS KNIGHT", "RIVET // TIN COURIER", "SABLE // DUNE TOW",
    "CINDER // CROWN OF RUST", "NIM // ORCHARD 9"
};
static const char *const ctrls[5] = {
    "ARROWS MOVE   SPACE SLASH   R RESTART",
    "ARROWS MOVE   SPACE JUMP/GLIDE   ENTER CARRY",
    "ARROWS MOVE   STAY NEAR TO TOW   R RESTART",
    "ARROWS MOVE   SPACE FIRE   R RESTART",
    "ARROWS MOVE   TOUCH SEEDS / NODES   R RESTART"
};
static const char *const winlines[5] = {
    "Briar lowers the blade.", "Rivet clocks out.", "Sable tows it home.",
    "The rust crown falls.", "The orchard breathes."
};
static const Color bg_top[5] = {
    { 18, 34, 26, 255 }, { 22, 34, 58, 255 }, { 84, 58, 40, 255 },
    { 34, 20, 24, 255 }, { 20, 38, 32, 255 }
};
static const Color bg_bot[5] = {
    { 52, 74, 52, 255 }, { 78, 66, 88, 255 }, { 184, 132, 84, 255 },
    { 92, 52, 48, 255 }, { 66, 92, 76, 255 }
};
static const float cam_off[5][3] = {
    { 0.0f, 4.6f, 5.8f }, { 0.0f, 3.8f, 6.4f }, { 0.0f, 3.5f, 7.4f },
    { 0.0f, 5.4f, 8.2f }, { 7.0f, 8.2f, 7.6f }
};
static const float cam_fov[5] = { 58, 66, 60, 52, 46 };

static float bx(int i) { return cosf(-1.5708f + (float)i * 2.0944f) * 2.6f; }
static float bz(int i) { return sinf(-1.5708f + (float)i * 2.0944f) * 2.6f - 1.0f; }
static float pad_x(int i) { return pad_xs[i]; }
static float pad_z(int i) { return pad_zs[i]; }
static float node_x(int i) { return node_xs[i]; }
static float node_z(int i) { return node_zs[i]; }

static Color accent(void) {
    return mode == 0 ? P_MINT : mode == 1 ? P_SKY : mode == 2 ? P_PEACH :
           mode == 3 ? P_ROSE : P_BUTTER;
}
static void ensure_pack(void) { t3_pack_load(&pack, 4); }
static void floor3(float sz, float uv, Color c) { t3_floor(pack.tex[0], 0, 0, sz, sz, uv, c); }
static void wallbox(float x, float z, float w, float h, float d, Color c) {
    t3_box(pack.tex[1], x, 0, z, w, h, d, 1.0f, c);
}
static int near(float x, float z, float r) { return t3_dist2(px, pz, x, z) < r * r; }

static void move(Input in, float sp, float dt, float lim) {
    float mx = (float)((in.right ? 1 : 0) - (in.left ? 1 : 0));
    float mz = (float)((in.down ? 1 : 0) - (in.up ? 1 : 0));
    px = t3_clamp(px + mx * sp * dt, -lim, lim);
    pz = t3_clamp(pz + mz * sp * dt, -lim, lim);
    if (mx || mz) face = atan2f(mx, mz);
}

static void hurt(int dmg) {
    health -= dmg; hurt_t = 0.8f;
    c_shake(4); c_sfx(SFX_HIT);
    if (health <= 0) { health = 0; over = 1; c_sfx(SFX_GAME_OVER); }
}

static void spawn_bolt(float x, float z, float tx, float tz, float sp) {
    float dx = tx - x, dz = tz - z;
    float d = sqrtf(dx * dx + dz * dz) + 0.01f;
    for (int i = 0; i < 8; i++) if (bolts[i].life <= 0) {
        bolts[i] = (HBolt){ x, z, dx / d * sp, dz / d * sp, 5.0f };
        break;
    }
}

static void update_bolts(float dt, int dmg, float rad) {
    for (int i = 0; i < 8; i++) if (bolts[i].life > 0) {
        HBolt *b = &bolts[i];
        b->x += b->vx * dt; b->z += b->vz * dt; b->life -= dt;
        if (hurt_t <= 0 && near(b->x, b->z, rad)) { b->life = 0; hurt(dmg); }
    }
}

static void orbit_drones(float dt, float sp, int dmg) {
    for (int i = 0; i < 3; i++) {
        HDrone *d = &drones[i];
        d->a += dt * (sp + i * 0.12f);
        d->x = d->cx + cosf(d->a) * d->r;
        d->z = d->cz + sinf(d->a * 1.3f) * d->r;
        if (hurt_t <= 0 && near(d->x, d->z, 1.15f)) hurt(dmg);
    }
}

static void setup(int m) {
    if (m < 0 || m > 4) m = 0;
    mode = m;
    memset(bolts, 0, sizeof bolts);
    memset(seed_got, 0, sizeof seed_got);
    memset(node_got, 0, sizeof node_got);
    px = 0; pz = 7; py = 0; vy = 0; face = T3_PI;
    health = 100; timer = 0; atk_cd = 0; hurt_t = 0; intro_t = 3.0f;
    anim = 0; fx_t = 0; slash_i = -1; towing = 0; over = won = 0;
    bulbs[0] = bulbs[1] = bulbs[2] = 0;
    carried = delivered = seeds_got = nodes = 0;
    rover_hp = enemy_hp = 0;
    boss_fire = 1.2f; rover_x = 0; rover_z = 5;
    enemy_x = 3.5f; enemy_z = -1; enemy_fire = 1.4f; enemy_dash_t = 2.2f;

    if (mode == 0) {
        pz = 6.5f; bulbs[0] = bulbs[1] = bulbs[2] = 2;
    } else if (mode == 1) {
        px = -7.5f; pz = 7.4f; timer = 90;
        drones[0] = (HDrone){ -4, 2, 0, -4, 2, 3.2f };
        drones[1] = (HDrone){ 3, -3, 2, 3, -3, 3.0f };
        drones[2] = (HDrone){ 5, 5, 4, 5, 5, 2.6f };
    } else if (mode == 2) {
        pz = 8; rover_hp = 100;
        drones[0] = (HDrone){ 0, 0, 0, 0, 0, 1.8f };
        drones[1] = (HDrone){ 0, 0, T3_PI, 0, 0, 1.8f };
    } else if (mode == 3) {
        pz = 6.2f; enemy_hp = 30;
    } else {
        pz = 8; timer = 80;
        drones[0] = (HDrone){ -4, 0, 0, -4, 0, 3.0f };
        drones[1] = (HDrone){ 4, 4, 2, 4, 4, 2.6f };
        drones[2] = (HDrone){ 0, -4, 4, 0, -4, 2.2f };
    }
    c_sfx(SFX_START);
}

void hero3d_kit_init(int m) { setup(m); }

static void slash(void) {
    if (atk_cd > 0 || over || won) return;
    atk_cd = 0.32f; fx_t = 0.16f;
    int best = -1;
    float bd = 1e9f;
    for (int i = 0; i < 3; i++) if (bulbs[i] > 0) {
        float d = t3_dist2(px, pz, bx(i), bz(i));
        if (d < bd) { bd = d; best = i; }
    }
    slash_i = best;
    if (best < 0 || bd > 19.36f) {
        c_sfx(SFX_TICK);
        return;
    }
    bulbs[best]--;
    c_shake(2);
    c_sfx(bulbs[best] > 0 ? SFX_HIT : SFX_LEVEL);
    if (!bulbs[0] && !bulbs[1] && !bulbs[2]) { won = 1; c_sfx(SFX_LEVEL); }
}

static void upd_moss(Input in, float dt) {
    move(in, 3.1f, dt, 9.0f);
    if (in.action) slash();
    if (won) return;
    boss_fire -= dt;
    if (boss_fire <= 0) {
        int alive = (bulbs[0] > 0) + (bulbs[1] > 0) + (bulbs[2] > 0);
        if (alive) {
            int k = (int)(core_rnd() % 3u);
            while (!bulbs[k]) k = (k + 1) % 3;
            spawn_bolt(bx(k), bz(k), px, pz, 2.1f);
            boss_fire = 1.55f - (float)(3 - alive) * 0.2f;
        } else boss_fire = 99;
    }
    update_bolts(dt, 12, 0.55f);
}

static void upd_tin(Input in, float dt) {
    timer -= dt;
    if (timer <= 0) { timer = 0; over = 1; c_sfx(SFX_GAME_OVER); return; }
    move(in, 4.2f, dt, 9.6f);
    if (py < 0.001f && in.action) { vy = 5.2f; py = 0.001f; c_sfx(SFX_TICK); }
    vy -= ((in.action_down && vy < 0) ? 2.2f : 11.0f) * dt;
    py += vy * dt;
    if (py < 0) { py = 0; vy = 0; }
    if (in.confirm) {
        if (!carried && delivered < 3 && near(-7.5f, 5.8f, 1.9f)) {
            carried = 1; c_sfx(SFX_COIN);
        } else if (carried && near(pad_x(delivered), pad_z(delivered), 2.2f)) {
            carried = 0; delivered++; c_sfx(SFX_LEVEL);
            if (delivered >= 3) { won = 1; c_sfx(SFX_LEVEL); }
        }
    }
    if (won) return;
    orbit_drones(dt, 0.55f, 14);
}

static void upd_dune(Input in, float dt) {
    move(in, 3.0f, dt, 13.0f);
    int now = near(rover_x, rover_z, 3.2f);
    towing = now;
    if (towing) rover_z -= 2.0f * dt;
    for (int i = 0; i < 2; i++) {
        HDrone *d = &drones[i];
        d->a += dt * (0.9f + i * 0.24f);
        float rr = 1.35f + sinf(d->a * 1.7f + (float)i);
        d->x = rover_x + cosf(d->a) * rr;
        d->z = rover_z + sinf(d->a) * rr;
        if (hurt_t <= 0 && t3_dist2(d->x, d->z, rover_x, rover_z) < 1.69f) {
            rover_hp -= 8; hurt_t = 0.9f; c_shake(4); c_sfx(SFX_HIT);
        }
    }
    if (rover_z <= -12.5f && rover_hp > 0) { won = 1; c_sfx(SFX_LEVEL); }
    if (rover_hp <= 0) { rover_hp = 0; over = 1; c_sfx(SFX_GAME_OVER); }
}

static void shoot_mech(void) {
    if (atk_cd > 0 || over || won) return;
    atk_cd = 0.3f; fx_t = 0.13f; enemy_hp -= 10;
    c_shake(2); c_sfx(SFX_HIT);
    if (enemy_hp <= 0) { enemy_hp = 0; won = 1; c_sfx(SFX_LEVEL); }
}

static void upd_crown(Input in, float dt) {
    move(in, 3.4f, dt, 8.6f);
    if (in.action) shoot_mech();
    if (won) return;
    enemy_dash_t -= dt;
    float dx = px - enemy_x, dz = pz - enemy_z;
    float d = sqrtf(dx * dx + dz * dz) + 0.01f;
    if (enemy_dash_t > 1.8f) {
        enemy_x = t3_clamp(enemy_x + dx / d * 7.0f * dt, -8.2f, 8.2f);
        enemy_z = t3_clamp(enemy_z + dz / d * 7.0f * dt, -8.2f, 8.2f);
        if (hurt_t <= 0 && d < 1.1f) hurt(12);
    } else {
        enemy_x = 3.5f + cosf(anim * 0.85f) * 1.4f;
        enemy_z = -1.0f + sinf(anim * 1.1f) * 1.4f;
    }
    if (enemy_dash_t <= 0) { enemy_dash_t = 2.2f; c_sfx(SFX_MOVE); }
    enemy_fire -= dt;
    if (enemy_fire <= 0) {
        enemy_fire = 1.05f;
        spawn_bolt(enemy_x, enemy_z, px, pz, 4.0f);
        c_sfx(SFX_TICK);
    }
    update_bolts(dt, 10, 0.5f);
}

static void upd_orchard(Input in, float dt) {
    (void)in;
    timer -= dt;
    if (timer <= 0) { timer = 0; over = 1; c_sfx(SFX_GAME_OVER); return; }
    move(in, 3.8f, dt, 9.6f);
    for (int i = 0; i < 5; i++) if (!seed_got[i] && near(seed_xs[i], seed_zs[i], 1.15f)) {
        seed_got[i] = 1; seeds_got++; c_sfx(SFX_COIN);
    }
    if (seeds_got >= 5) for (int i = 0; i < 3; i++)
        if (!node_got[i] && near(node_x(i), node_z(i), 1.7f)) {
            node_got[i] = 1; nodes++; c_sfx(SFX_LEVEL); c_shake(2);
            if (nodes >= 3) { won = 1; c_sfx(SFX_LEVEL); return; }
        }
    orbit_drones(dt, 0.5f, 12);
}

void hero3d_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) hero3d_kit_init(mode);
        return;
    }
    if (in.restart) { hero3d_kit_init(mode); return; }
    if (intro_t > 0) {
        intro_t -= dt;
        if (in.action || in.confirm) intro_t = 0;
        return;
    }
    anim += dt;
    if (hurt_t > 0) hurt_t -= dt;
    if (atk_cd > 0) atk_cd -= dt;
    if (fx_t > 0) fx_t -= dt;
    if (mode == 0) upd_moss(in, dt);
    else if (mode == 1) upd_tin(in, dt);
    else if (mode == 2) upd_dune(in, dt);
    else if (mode == 3) upd_crown(in, dt);
    else upd_orchard(in, dt);
}

static void drone_draw(const HDrone *d, float y) {
    DrawCube((Vector3){ d->x, y, d->z }, 0.7f, 0.3f, 0.7f, P_ROSE);
    DrawCubeWires((Vector3){ d->x, y, d->z }, 0.76f, 0.36f, 0.76f, P_CREAM);
    DrawSphere((Vector3){ d->x, y - 0.18f, d->z }, 0.17f, P_BUTTER);
}

static void player_draw(Color suit, Color trim, Color acc, int gear) {
    static const float gx[5] = { -0.64f, 0.0f, 0.63f, 0.5f, -0.56f };
    static const float gy[5] = { 0.74f, 1.78f, 0.98f, 1.0f, 0.56f };
    static const float gs[5] = { 0.5f, 0.56f, 0.34f, 0.3f, 0.36f };
    float fx = sinf(face), fz = cosf(face);
    for (int i = 0; i < 2; i++) {
        float sg = i ? 1.0f : -1.0f;
        DrawCube((Vector3){ px + sg * 0.2f, py + 0.24f, pz }, 0.22f, 0.48f, 0.26f, trim);
    }
    DrawCube((Vector3){ px, py + 0.8f, pz }, 0.8f, 0.72f, 0.64f, suit);
    DrawSphere((Vector3){ px, py + 1.32f, pz }, 0.33f, P_CREAM);
    DrawCube((Vector3){ px + fx * 0.27f, py + 1.3f, pz + fz * 0.27f }, 0.22f, 0.1f, 0.08f, acc);
    float gsz = (gear == 1 && !carried) ? 0.2f : gs[gear];
    DrawCube((Vector3){ px + gx[gear], py + gy[gear], pz }, gsz,
             gear == 2 ? 1.1f : gsz, gsz, gear == 3 ? acc : P_BUTTER);
    if (gear == 0)
        DrawLine3D((Vector3){ px + 0.62f, py + 1.45f, pz },
                   (Vector3){ px + 0.62f, py + 0.4f, pz }, P_CREAM);
}

static void draw_moss(void) {
    Color t = { 150, 220, 170, 255 };
    floor3(24, 1.7f, t);
    for (int i = 0; i < 4; i++) {
        if (i == 1) continue; // keep the camera side open
        float a = (float)i * 1.5708f;
        wallbox(cosf(a) * 8, sinf(a) * 8, 1.4f, 1.6f, 1.0f, (Color){ 108, 154, 118, 255 });
    }
    DrawCylinder((Vector3){ 0, 0.2f, -1 }, 0.55f, 0.95f, 2.5f, 8, P_SAGE);
    DrawSphere((Vector3){ 0, 2.3f, -1 }, 0.7f, P_PEACH);
    for (int i = 0; i < 3; i++)
        DrawSphere((Vector3){ bx(i), 2.3f, bz(i) }, 0.54f,
                   bulbs[i] > 0 ? (i == 0 ? P_ROSE : i == 1 ? P_BUTTER : P_SKY) : P_PLUM2);
    for (int i = 0; i < 8; i++) if (bolts[i].life > 0)
        DrawSphere((Vector3){ bolts[i].x, 0.5f, bolts[i].z }, 0.2f, P_ROSE);
    player_draw(P_MINT, P_SAGE, P_BUTTER, 0);
    if (fx_t > 0 && slash_i >= 0)
        DrawLine3D((Vector3){ px, 1.0f, pz }, (Vector3){ bx(slash_i), 2.2f, bz(slash_i) }, P_BUTTER);
}

static void draw_tin(void) {
    Color t = { 178, 205, 230, 255 };
    floor3(21, 1.4f, t);
    for (int i = 0; i < 4; i++) {
        if (i < 2) wallbox(i ? 10.4f : -10.4f, 0, 0.6f, 0.8f, 21, t);
        else wallbox(0, i == 2 ? -10.4f : 10.4f, 21, 0.8f, 0.6f, t);
    }
    DrawCube((Vector3){ -7.5f, 0.3f, 5.8f }, 2.1f, 0.6f, 1.8f, P_PEACH);
    for (int i = delivered + carried; i < 3; i++)
        DrawCube((Vector3){ -8.0f + i * 0.5f, 0.85f, 5.8f }, 0.42f, 0.42f, 0.42f, P_BUTTER);
    for (int i = 0; i < 3; i++)
        t3_box(pack.tex[2], pad_x(i), 0, pad_z(i), 1.8f, 0.08f, 1.8f, 1.0f,
               i == delivered ? P_BUTTER : P_PLUM2);
    for (int i = 0; i < 3; i++) drone_draw(&drones[i], 2.1f + sinf(anim * 2.5f + i) * 0.2f);
    player_draw(P_SKY, P_CREAM, P_BUTTER, 1);
}

static void draw_dune(void) {
    Color t = { 235, 196, 142, 255 };
    t3_floor(pack.tex[0], 0, 0, 32, 34, 2.1f, t);
    for (int i = 0; i < 3; i++) {
        float x = (i & 1) ? 9.5f : -9.5f, z = -10.0f + (float)i * 7.0f;
        t3_box(pack.tex[1], x, 0, z, 4.0f, 0.8f + (float)(i & 2) * 0.2f, 6.0f, 1.5f,
               (Color){ 210, 168, 116, 255 });
    }
    for (int i = 0; i < 2; i++)
        t3_box(pack.tex[2], i ? 2.4f : -2.4f, 0, -14.0f, 0.7f, 3.4f, 0.7f, 1.0f, t);
    DrawCube((Vector3){ 0, 3.5f, -14.0f }, 5.5f, 0.55f, 0.8f, P_PEACH);
    DrawCube((Vector3){ rover_x, 0.55f, rover_z }, 1.5f, 0.62f, 2.1f, P_PEACH);
    for (int i = 0; i < 2; i++)
        DrawSphere((Vector3){ rover_x + (i ? 0.9f : -0.9f), 0.3f, rover_z - 0.7f }, 0.3f, P_PLUM);
    for (int i = 0; i < 2; i++) drone_draw(&drones[i], 1.6f + sinf(anim * 3.0f + i) * 0.2f);
    player_draw(P_PEACH, P_PLUM2, P_BUTTER, 2);
    if (towing) DrawLine3D((Vector3){ px, 0.9f, pz }, (Vector3){ rover_x, 0.8f, rover_z + 0.8f }, P_BUTTER);
}

static void draw_crown(void) {
    Color t = { 210, 154, 142, 255 };
    floor3(20, 1.5f, t);
    for (int i = 0; i < 4; i++) {
        float a = (float)i * 1.5708f;
        wallbox(cosf(a) * 9, sinf(a) * 9, 1.7f, 1.4f, 1.7f, (Color){ 116, 84, 84, 255 });
    }
    for (int i = 0; i < 2; i++)
        DrawCube((Vector3){ enemy_x + (i ? 0.34f : -0.34f), 0.5f, enemy_z },
                 0.3f, 0.95f, 0.4f, P_PLUM2);
    DrawCube((Vector3){ enemy_x, 1.35f, enemy_z }, 1.2f, 0.85f, 0.9f, P_PEACH);
    DrawSphere((Vector3){ enemy_x, 2.0f, enemy_z }, 0.42f, P_CREAM);
    DrawCube((Vector3){ enemy_x, 2.42f, enemy_z }, 0.62f, 0.18f, 0.62f, P_BUTTER);
    for (int i = 0; i < 8; i++) if (bolts[i].life > 0)
        DrawSphere((Vector3){ bolts[i].x, 1.15f, bolts[i].z }, 0.18f, P_ROSE);
    player_draw(P_ROSE, P_PLUM2, P_BUTTER, 3);
    if (fx_t > 0) DrawLine3D((Vector3){ px, 1.15f, pz }, (Vector3){ enemy_x, 1.45f, enemy_z }, P_BUTTER);
}

static void draw_orchard(void) {
    Color t = { 164, 220, 184, 255 };
    floor3(24, 1.6f, t);
    for (int i = 0; i < 3; i++) {
        float a = (float)i * 2.0944f + 0.4f;
        float x = cosf(a) * 6.5f, z = sinf(a) * 6.5f;
        DrawCube((Vector3){ x, 0.85f, z }, 0.3f, 1.7f, 0.3f, P_PLUM2);
        DrawSphere((Vector3){ x, 1.95f, z }, 0.65f, i & 1 ? P_MINT : P_SAGE);
    }
    for (int i = 0; i < 5; i++) if (!seed_got[i])
        DrawCube((Vector3){ seed_xs[i], 0.55f + sinf(anim * 2.0f + i) * 0.12f, seed_zs[i] },
                 0.3f, 0.42f, 0.3f, P_BUTTER);
    for (int i = 0; i < 3; i++)
        t3_box(pack.tex[1], node_x(i), 0, node_z(i), 1.1f, 0.5f, 1.1f, 0.8f,
               node_got[i] ? P_MINT : P_ROSE);
    for (int i = 0; i < 3; i++) drone_draw(&drones[i], 1.7f + sinf(anim * 2.2f + i) * 0.25f);
    player_draw(P_MINT, P_PLUM2, P_BUTTER, 4);
}

static const char *stats(void) {
    if (mode == 0) return TextFormat("HP %d   BULBS %d/3", (int)health,
                                     (bulbs[0] > 0) + (bulbs[1] > 0) + (bulbs[2] > 0));
    if (mode == 1) return TextFormat("TIME %d   PADS %d/3   %s", (int)timer, delivered,
                                     carried ? "CARRY" : "EMPTY");
    if (mode == 2) return TextFormat("ROVER %d   GATE %d   %s", rover_hp,
                                     (int)(rover_z + 13.5f) > 0 ? (int)(rover_z + 13.5f) : 0,
                                     towing ? "TOW" : "SLACK");
    if (mode == 3) return TextFormat("YOU %d   VESPER %d", (int)health, enemy_hp);
    return TextFormat("TIME %d   SEEDS %d/5   FIX %d/3", (int)timer, seeds_got, nodes);
}

void hero3d_kit_draw(void) {
    ensure_pack();
    Color acc = accent();
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, bg_top[mode], bg_bot[mode]);

    Camera3D cam = { 0 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.projection = CAMERA_PERSPECTIVE;
    float tx = px, tz = pz;
    if (mode == 2) { tx = rover_x; tz = rover_z; }
    if (mode == 3) { tx = (px + enemy_x) * 0.5f; tz = (pz + enemy_z) * 0.5f; }
    cam.position = (Vector3){ tx + cam_off[mode][0], py + cam_off[mode][1], tz + cam_off[mode][2] };
    cam.target = (Vector3){ tx, py + 1.2f, tz - 1.5f };
    cam.fovy = cam_fov[mode];

    BeginMode3D(cam);
    if (mode == 0) draw_moss();
    else if (mode == 1) draw_tin();
    else if (mode == 2) draw_dune();
    else if (mode == 3) draw_crown();
    else draw_orchard();
    EndMode3D();

    c_rect(0, 0, SCREEN_W, 31, (Color){ 18, 14, 20, 235 });
    c_text_scale(titles[mode], 6, 7, 1, P_CREAM);
    c_text_scale(stats(), 232, 11, 1, P_CREAM);

    if (intro_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 10, 10, 242 });
        c_text_center(titles[mode], 240, 64, 30, acc);
        c_text_center(roles[mode], 240, 104, 10, P_CREAM);
        c_text_center(ctrls[mode], 240, 166, 8, P_BUTTER);
        c_text_center("ENTER BEGIN", 240, 198, 8, acc);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 8, 8, 10, 232 });
        c_panel(88, 62, 304, 142);
        c_text_center(won ? "CLEAR" : "DOWN", 240, 80, 20, won ? P_SAGE : P_ROSE);
        c_text_center(won ? winlines[mode] : "The run ends here.", 240, 112, 8, P_PLUM2);
        c_text_center("R TO REPLAY", 240, 174, 8, P_PLUM2);
    }
}

const char *hero3d_kit_hud(void) {
    return TextFormat("%s   %s", titles[mode], stats());
}
