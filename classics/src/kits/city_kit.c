#include "city_kit.h"
#include "rlgl.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

#define WORLD 180.0f
#define CELL 30.0f
#define ROADW 8.0f
#define MAXB 180
#define MAXC 28
#define MAXP 16

enum { C_PARK, C_TRAFFIC, C_POLICE, C_PLAYER };

typedef struct { float x, z, w, d, h; int tex; } Bld;
typedef struct { float x, z, yaw, speed, hp; int kind, color; bool alive; } Car;
typedef struct { float x, z, yaw, speed; int color; bool alive; } Ped;

static Bld bld[MAXB];
static int nb;
static Car cars[MAXC];
static int nc;
static Ped peds[MAXP];
static int np;
static float px, pz, pyaw;
static float camx, camy, camz;
static float safe_x = 135, safe_z = 135;
static bool on_foot, over;
static int player_car, cash, health, wanted, deliveries, mission;
static float msg_t, world_t, cop_t;
static char msg[48];

static Texture2D facade_tex[3], road_tex, walk_tex, grass_tex;
static bool assets_ready;

typedef struct { float x, z; } Tree;
static Tree trees[24];
static int ntrees;

static unsigned hash2(int x, int y) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static void ipx(Image *im, int x, int y, int r, int g, int b) {
    if (x < 0 || x >= im->width || y < 0 || y >= im->height) return;
    unsigned char *p = (unsigned char *)im->data + (y * im->width + x) * 4;
    p[0] = (unsigned char)r; p[1] = (unsigned char)g; p[2] = (unsigned char)b; p[3] = 255;
}

static Texture2D make_tex(Image im) {
    Texture2D t = LoadTextureFromImage(im);
    SetTextureFilter(t, TEXTURE_FILTER_POINT);
    UnloadImage(im);
    return t;
}


static void gen_facade(int id) {
    Image im = GenImageColor(64, 64, (Color){ 0, 0, 0, 255 });
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        int n = (int)(hash2(x + id * 23, y + id * 31) & 31);
        int r, g, b;
        if (id == 0) {
            r = 92 + n; g = 50 + n / 2; b = 44 + n / 3;
            if (y % 9 == 0 || (x + (y / 9) * 8) % 18 < 1) { r = 38; g = 32; b = 30; }
        } else if (id == 1) {
            r = 52 + n / 2; g = 58 + n / 2; b = 70 + n / 2;
            if (x % 12 < 1 || y % 12 < 1) { r = 20; g = 22; b = 28; }
            if (x % 12 == 3 && y % 12 == 3) { r = 120; g = 150; b = 124; }
        } else {
            r = 68 + n / 2; g = 66 + n / 2; b = 72 + n / 2;
            if (x % 16 < 1 || y % 16 < 1) { r = 34; g = 32; b = 38; }
        }
        int wx = x % 24, wy = y % 22;
        if (wx > 5 && wx < 17 && wy > 4 && wy < 16 && (y / 22) % 2 == 0) {
            int lit = (int)(hash2(x, y) & 15);
            r = 190 + lit; g = 174 + lit; b = 116 + lit / 2;
            if (lit < 4) { r = 74; g = 66; b = 54; }
            if (wx == 6 || wx == 16 || wy == 5 || wy == 15) { r = 30; g = 26; b = 26; }
            if (wx == 11) { r = 26; g = 24; b = 24; }
        }
        ipx(&im, x, y, r, g, b);
    }
    facade_tex[id] = make_tex(im);
}

static void gen_ground(void) {
    Image im = GenImageColor(64, 64, (Color){ 0, 0, 0, 255 });
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        int n = (int)(hash2(x, y) & 31);
        ipx(&im, x, y, 42 + n / 3, 40 + n / 3, 44 + n / 4);
    }
    road_tex = make_tex(im);

    im = GenImageColor(64, 64, (Color){ 0, 0, 0, 255 });
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        int n = (int)(hash2(x + 7, y + 11) & 30);
        int r = 92 + n, g = 88 + n, b = 84 + n;
        if (x % 16 < 1 || y % 16 < 1) { r = 52; g = 50; b = 48; }
        ipx(&im, x, y, r, g, b);
    }
    walk_tex = make_tex(im);

    im = GenImageColor(64, 64, (Color){ 0, 0, 0, 255 });
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        int n = (int)(hash2(x + 3, y + 9) & 31);
        int r = 54 + n / 3, g = 88 + n / 2, b = 50 + n / 3;
        if ((hash2(x, y) & 31) == 0) g += 18;
        ipx(&im, x, y, r, g, b);
    }
    grass_tex = make_tex(im);
}

static void ensure_assets(void) {
    if (assets_ready) return;
    for (int i = 0; i < 3; i++) {
        gen_facade(i);
        SetTextureWrap(facade_tex[i], TEXTURE_WRAP_REPEAT);
    }
    gen_ground();
    SetTextureWrap(road_tex, TEXTURE_WRAP_REPEAT);
    SetTextureWrap(walk_tex, TEXTURE_WRAP_REPEAT);
    SetTextureWrap(grass_tex, TEXTURE_WRAP_REPEAT);
    assets_ready = true;
}

static void gen_city(void) {
    nb = 0; ntrees = 0;
    for (int by = 0; by < 6; by++) for (int bx = 0; bx < 6; bx++) {
        float cx = 15 + bx * CELL, cz = 15 + by * CELL;
        unsigned h = hash2(bx, by);
        if (bx == 4 && by == 4) continue;
        if (h % 9 == 0) {
            if (ntrees < 24) trees[ntrees++] = (Tree){ cx - 4 + (h >> 4) % 8, cz - 4 + (h >> 8) % 8 };
            if (ntrees < 24) trees[ntrees++] = (Tree){ cx + 3, cz + 3 };
            continue;
        }
        for (int i = 0; i < 4; i++) {
            float ox = (i & 1) ? 5.0f : -5.0f;
            float oz = (i & 2) ? 5.0f : -5.0f;
            float w = 6.0f + (float)(h % 3);
            float d = 6.0f + (float)((h >> 4) % 3);
            float ht = 8.0f + (float)((h >> 8) % 18);
            bld[nb++] = (Bld){ cx + ox, cz + oz, w, d, ht, (int)((h >> 3) % 3) };
        }
    }
}

static void add_car(int kind, float x, float z, float yaw, int color) {
    if (nc >= MAXC) return;
    cars[nc++] = (Car){ x, z, yaw, 0, 100, kind, color, true };
}

static void add_ped(float x, float z, int color) {
    if (np >= MAXP) return;
    peds[np++] = (Ped){ x, z, 0, 1.2f, color, true };
}

static void spawn_police(void) {
    for (int t = 0; t < 60; t++) {
        int k = (int)(hash2(t + nc, wanted * 17) % 7);
        float x = k * CELL;
        float z = 20 + (float)(hash2(t + 2, nc) % 140);
        float dx = px - x, dz = pz - z;
        if (dx * dx + dz * dz < 30 * 30) continue;
        add_car(C_POLICE, x, z, atan2f(dz, dx), 4);
        return;
    }
}

static void reset_world(void) {
    memset(cars, 0, sizeof cars);
    memset(peds, 0, sizeof peds);
    memset(bld, 0, sizeof bld);
    nc = np = 0;
    gen_city();
    px = 30; pz = 15; pyaw = 1.5708f;
    on_foot = true; player_car = -1;
    cash = 0; health = 100; wanted = 0; deliveries = 0; mission = 0;
    over = false; msg_t = 0; world_t = 0; cop_t = 0; msg[0] = 0;
    camx = px; camy = 5; camz = pz - 9;
    add_car(C_PARK, 30, 19, 1.5708f, 0);
    for (int i = 0; i < 8; i++) {
        int k = (i * 3 + 1) % 7;
        add_car(C_PARK, k * CELL, 28 + (i * 17) % 105, (i & 1) ? 0 : 1.5708f, i & 3);
    }
    add_car(C_PARK, safe_x + 7, safe_z, 0, 1);
    for (int i = 0; i < 6; i++) {
        int k = (i * 2 + 1) % 7;
        float z = 50 + i * 18;
        add_car(C_TRAFFIC, k * CELL, z, (i & 2) ? -1.5708f : 1.5708f, i & 3);
        cars[nc - 1].speed = 7;
    }
    for (int i = 0; i < 10; i++) {
        int b = (i * 5 + 1) % 6;
        add_ped(15 + b * 30 + ((i & 1) ? 9 : -9), 15 + ((i * 7) % 6) * 30, i % 3);
    }
}

void city_kit_init(void) {
    reset_world();
}

static void msg_set(const char *s, float t) {
    snprintf(msg, sizeof msg, "%s", s);
    msg_t = t;
}

static bool solid_circle(float x, float z, float r) {
    if (x - r < 0 || x + r > WORLD || z - r < 0 || z + r > WORLD) return true;
    for (int i = 0; i < nb; i++) {
        Bld *b = &bld[i];
        if (x + r > b->x - b->w * 0.5f && x - r < b->x + b->w * 0.5f &&
            z + r > b->z - b->d * 0.5f && z - r < b->z + b->d * 0.5f) return true;
    }
    return false;
}

static int nearest_car(void) {
    int best = -1;
    float bd = 7 * 7;
    for (int i = 0; i < nc; i++) if (cars[i].alive && cars[i].kind != C_PLAYER) {
        float dx = cars[i].x - px, dz = cars[i].z - pz;
        float d = dx * dx + dz * dz;
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

static void enter_car(int i) {
    Car *c = &cars[i];
    player_car = i;
    c->kind = C_PLAYER;
    c->speed = 0;
    on_foot = false;
    px = c->x; pz = c->z; pyaw = c->yaw;
    mission = 1;
    wanted = 1 + deliveries / 2;
    if (wanted > 5) wanted = 5;
    for (int k = 0; k < wanted + 1; k++) spawn_police();
    msg_set("STOLEN! TO THE YARD", 2.5f);
    c_sfx(SFX_START);
}

static void exit_car(void) {
    Car *c = &cars[player_car];
    c->kind = C_PARK;
    c->speed = 0;
    px = c->x; pz = c->z; pyaw = c->yaw;
    on_foot = true;
    player_car = -1;
    msg_set("ON FOOT", 1.0f);
}

static void deliver(void) {
    Car *c = &cars[player_car];
    cash += 500 + wanted * 100;
    deliveries++;
    health += 20; if (health > 100) health = 100;
    wanted = 0;
    for (int i = 0; i < nc; i++) if (cars[i].kind == C_POLICE) cars[i].alive = false;
    c->kind = C_PARK;
    c->speed = 0;
    px = c->x; pz = c->z;
    on_foot = true;
    player_car = -1;
    mission = 0;
    add_car(C_PARK, safe_x + 7, safe_z, 0, 1);
    msg_set("DELIVERED! STEAL ANOTHER", 3.0f);
    c_sfx(SFX_LEVEL);
}

static void damage(int d) {
    health -= d;
    c_shake(2);
    c_sfx(SFX_HIT);
    if (health <= 0) { health = 0; over = true; c_sfx(SFX_GAME_OVER); }
}

static void ped_hit(Car *c) {
    if (fabsf(c->speed) < 4) return;
    for (int i = 0; i < np; i++) if (peds[i].alive) {
        float dx = peds[i].x - c->x, dz = peds[i].z - c->z;
        if (dx * dx + dz * dz < 2.4f * 2.4f) {
            peds[i].alive = false;
            wanted++; if (wanted > 5) wanted = 5;
            msg_set("HIT! HEAT UP", 1.3f);
            c_sfx(SFX_HIT);
        }
    }
}

void city_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) reset_world();
        return;
    }
    if (in.restart) { reset_world(); return; }
    world_t += dt;
    if (msg_t > 0) msg_t -= dt;
    if (cop_t > 0) cop_t -= dt;

    if (on_foot) {
        float turn = (in.right ? 1 : 0) - (in.left ? 1 : 0);
        float fwd = (in.up ? 1 : 0) - (in.down ? 1 : 0);
        pyaw += turn * 2.4f * dt;
        if (fwd) {
            float nx = px + cosf(pyaw) * fwd * 4.2f * dt;
            float nz = pz + sinf(pyaw) * fwd * 4.2f * dt;
            if (!solid_circle(nx, pz, 0.6f)) px = nx;
            if (!solid_circle(px, nz, 0.6f)) pz = nz;
        }
        if (in.confirm) {
            int i = nearest_car();
            if (i >= 0) enter_car(i);
            else msg_set("NO CAR NEARBY", 1.0f);
        }
    } else {
        Car *c = &cars[player_car];
        float throttle = (in.up ? 1 : 0) - (in.down ? 1 : 0);
        float steer = (in.right ? 1 : 0) - (in.left ? 1 : 0);
        c->speed += throttle * 26.0f * dt;
        if (in.action_down) c->speed *= 0.94f;
        c->speed *= 0.995f;
        if (c->speed > 34) c->speed = 34;
        if (c->speed < -11) c->speed = -11;
        if (fabsf(c->speed) > 1.0f) c->yaw += steer * 1.8f * dt * fminf(1.0f, fabsf(c->speed) / 14.0f);
        float nx = c->x + cosf(c->yaw) * c->speed * dt;
        float nz = c->z + sinf(c->yaw) * c->speed * dt;
        float ox = c->x, oz = c->z;
        c->x = nx; c->z = nz;
        if (solid_circle(c->x, c->z, 1.6f)) {
            c->x = ox; c->z = oz;
            c->speed *= -0.25f;
            damage(3);
        }
        px = c->x; pz = c->z; pyaw = c->yaw;
        for (int i = 0; i < nc; i++) if (cars[i].alive && i != player_car &&
            (cars[i].kind == C_TRAFFIC || cars[i].kind == C_POLICE)) {
            float dx = cars[i].x - c->x, dz = cars[i].z - c->z;
            if (dx * dx + dz * dz < 2.8f * 2.8f) {
                c->speed *= 0.45f; cars[i].speed *= 0.2f; damage(4); c_shake(3);
            }
        }
        ped_hit(c);
        if (mission == 1) {
            float dx = safe_x - c->x, dz = safe_z - c->z;
            if (dx * dx + dz * dz < 7 * 7) deliver();
        }
        if (in.confirm && fabsf(c->speed) < 2.5f) exit_car();
    }

    for (int i = 0; i < nc; i++) if (cars[i].alive) {
        Car *c = &cars[i];
        if (c->kind == C_TRAFFIC) {
            c->x += cosf(c->yaw) * c->speed * dt;
            c->z += sinf(c->yaw) * c->speed * dt;
            if (c->x < 0) c->x = WORLD;
            if (c->x > WORLD) c->x = 0;
            if (c->z < 0) c->z = WORLD;
            if (c->z > WORLD) c->z = 0;
        } else if (c->kind == C_POLICE) {
            float dx = px - c->x, dz = pz - c->z;
            float d = sqrtf(dx * dx + dz * dz);
            if (d < 0.5f) d = 0.5f;
            float want = atan2f(dz, dx);
            float diff = want - c->yaw;
            while (diff > 3.14159f) diff -= 6.28318f;
            while (diff < -3.14159f) diff += 6.28318f;
            c->yaw += (diff > 0 ? 1 : -1) * fminf(fabsf(diff), 2.2f * dt);
            float sp = 12 + deliveries * 0.8f;
            if (sp > 20) sp = 20;
            float nx = c->x + cosf(c->yaw) * sp * dt;
            float nz = c->z + sinf(c->yaw) * sp * dt;
            if (!solid_circle(nx, c->z, 1.3f)) c->x = nx;
            if (!solid_circle(c->x, nz, 1.3f)) c->z = nz;
            if (d < 4.0f && cop_t <= 0) { damage(8); cop_t = 0.9f; }
        }
    }

    for (int i = 0; i < np; i++) if (peds[i].alive) {
        Ped *p = &peds[i];
        p->yaw += sinf(i + world_t * 0.4f) * dt;
        float nx = p->x + cosf(p->yaw) * p->speed * dt;
        float nz = p->z + sinf(p->yaw) * p->speed * dt;
        if (!solid_circle(nx, p->z, 0.5f)) p->x = nx;
        if (!solid_circle(p->x, nz, 0.5f)) p->z = nz;
    }
}

static void draw_floor(Texture2D t, float x, float z, float w, float d) {
    rlSetTexture(t.id);
    rlBegin(RL_QUADS);
    rlColor4ub(255, 255, 255, 255);
    float u = w / 8.0f, v = d / 8.0f;
    rlTexCoord2f(0, 0);  rlVertex3f(x - w * 0.5f, 0.02f, z - d * 0.5f);
    rlTexCoord2f(u, 0);  rlVertex3f(x + w * 0.5f, 0.02f, z - d * 0.5f);
    rlTexCoord2f(u, v);  rlVertex3f(x + w * 0.5f, 0.02f, z + d * 0.5f);
    rlTexCoord2f(0, v);  rlVertex3f(x - w * 0.5f, 0.02f, z + d * 0.5f);
    rlEnd();
    rlSetTexture(0);
}

static void draw_roads(void) {
    for (int k = 0; k <= 6; k++) {
        float x = k * CELL;
        draw_floor(road_tex, x, 90, ROADW, 180);
        draw_floor(road_tex, 90, x, 180, ROADW);
    }
    for (int by = 0; by < 6; by++) for (int bx = 0; bx < 6; bx++) {
        float cx = 15 + bx * CELL, cz = 15 + by * CELL;
        if (hash2(bx, by) % 9 == 0) draw_floor(grass_tex, cx, cz, 22, 22);
        else draw_floor(walk_tex, cx, cz, 22, 22);
    }
    for (int k = 0; k <= 6; k++) {
        for (int j = 4; j < 176; j += 12) {
            DrawCube((Vector3){ k * CELL, 0.08f, (float)j }, 0.18f, 0.02f, 4, (Color){ 230, 198, 102, 255 });
            DrawCube((Vector3){ (float)j, 0.08f, k * CELL }, 4, 0.02f, 0.18f, (Color){ 230, 198, 102, 255 });
        }
    }
    for (int x = 0; x <= 6; x++) for (int z = 0; z <= 6; z++) {
        DrawCube((Vector3){ x * CELL, 0.05f, z * CELL }, 9, 0.03f, 1.5f, (Color){ 210, 202, 186, 255 });
        DrawCube((Vector3){ x * CELL, 0.05f, z * CELL }, 1.5f, 0.03f, 9, (Color){ 210, 202, 186, 255 });
    }
}

static void draw_wall_box(Texture2D t, float x, float z, float w, float d, float h) {
    float hw = w * 0.5f, hd = d * 0.5f;
    rlSetTexture(t.id);
    rlBegin(RL_QUADS);
    rlColor4ub(255, 255, 255, 255);
    // +Z and -Z
    rlTexCoord2f(0, 0); rlVertex3f(x - hw, 0, z + hd);
    rlTexCoord2f(1, 0); rlVertex3f(x + hw, 0, z + hd);
    rlTexCoord2f(1, 1); rlVertex3f(x + hw, h, z + hd);
    rlTexCoord2f(0, 1); rlVertex3f(x - hw, h, z + hd);
    rlTexCoord2f(1, 0); rlVertex3f(x + hw, 0, z - hd);
    rlTexCoord2f(0, 0); rlVertex3f(x - hw, 0, z - hd);
    rlTexCoord2f(0, 1); rlVertex3f(x - hw, h, z - hd);
    rlTexCoord2f(1, 1); rlVertex3f(x + hw, h, z - hd);
    // +X and -X
    rlTexCoord2f(0, 0); rlVertex3f(x + hw, 0, z + hd);
    rlTexCoord2f(1, 0); rlVertex3f(x + hw, 0, z - hd);
    rlTexCoord2f(1, 1); rlVertex3f(x + hw, h, z - hd);
    rlTexCoord2f(0, 1); rlVertex3f(x + hw, h, z + hd);
    rlTexCoord2f(1, 0); rlVertex3f(x - hw, 0, z - hd);
    rlTexCoord2f(0, 0); rlVertex3f(x - hw, 0, z + hd);
    rlTexCoord2f(0, 1); rlVertex3f(x - hw, h, z + hd);
    rlTexCoord2f(1, 1); rlVertex3f(x - hw, h, z - hd);
    rlEnd();
    rlSetTexture(0);
}

static void draw_buildings(void) {
    for (int i = 0; i < nb; i++) {
        Bld *b = &bld[i];
        DrawCube((Vector3){ b->x + 1, 0.03f, b->z + 1 }, b->w + 1, 0.03f, b->d + 1, (Color){ 0, 0, 0, 45 });
        draw_wall_box(facade_tex[b->tex], b->x, b->z, b->w, b->d, b->h);
        Color roof = b->tex == 0 ? (Color){ 92, 58, 48, 255 } :
                     b->tex == 1 ? (Color){ 52, 62, 72, 255 } : (Color){ 86, 80, 84, 255 };
        DrawCube((Vector3){ b->x, b->h + 0.2f, b->z }, b->w + 0.4f, 0.4f, b->d + 0.4f, roof);
        DrawCubeWires((Vector3){ b->x, b->h * 0.5f, b->z }, b->w, b->h, b->d,
                      (Color){ 22, 18, 22, 110 });
        if (b->h > 18) {
            DrawCube((Vector3){ b->x - b->w * 0.2f, b->h + 0.7f, b->z + b->d * 0.2f },
                     1.2f, 0.8f, 1.2f, (Color){ 120, 112, 100, 255 });
        }
    }
    for (int i = 0; i < ntrees; i++) {
        float x = trees[i].x, z = trees[i].z;
        DrawCube((Vector3){ x + 1.5f, 0.03f, z + 1.5f }, 3, 0.03f, 3, (Color){ 0, 0, 0, 35 });
        DrawCylinder((Vector3){ x, 1.2f, z }, 0.18f, 0.28f, 2.4f, 6, (Color){ 86, 58, 38, 255 });
        DrawSphere((Vector3){ x, 3.2f, z }, 1.8f, (Color){ 54, 104, 56, 255 });
        DrawSphere((Vector3){ x - 0.6f, 3.8f, z + 0.3f }, 1.15f, (Color){ 78, 126, 62, 255 });
    }
    for (int k = 0; k <= 6; k += 2) for (int j = 0; j <= 6; j += 2) {
        float x = k * CELL + 5.5f, z = j * CELL + 5.5f;
        DrawCylinder((Vector3){ x, 1.8f, z }, 0.12f, 0.18f, 3.6f, 6, (Color){ 44, 42, 46, 255 });
        DrawSphere((Vector3){ x, 3.8f, z }, 0.32f, (Color){ 246, 224, 148, 255 });
        DrawPlane((Vector3){ x, 0.08f, z }, (Vector2){ 7, 7 }, (Color){ 246, 224, 148, 30 });
    }
}

static void draw_car(Car *c) {
    rlPushMatrix();
    rlTranslatef(c->x, 0.0f, c->z);
    rlRotatef(c->yaw * RAD2DEG, 0, 1, 0);
    Color body = c->kind == C_POLICE ? (Color){ 220, 216, 198, 255 } :
                 c->color == 0 ? (Color){ 196, 106, 100, 255 } :
                 c->color == 1 ? (Color){ 106, 154, 130, 255 } :
                 c->color == 2 ? (Color){ 208, 178, 92, 255 } : (Color){ 144, 126, 182, 255 };
    DrawCube((Vector3){ 0, 0.02f, 0 }, 4.2f, 0.02f, 2.2f, (Color){ 0, 0, 0, 80 });
    DrawCube((Vector3){ 0, 0.55f, 0 }, 3.8f, 0.48f, 1.9f, body);
    DrawCubeWires((Vector3){ 0, 0.55f, 0 }, 3.8f, 0.48f, 1.9f, (Color){ 24, 20, 24, 120 });
    DrawCube((Vector3){ -0.25f, 0.96f, 0 }, 1.8f, 0.5f, 1.55f, (Color){ 46, 44, 56, 255 });
    DrawCube((Vector3){ 0.55f, 1.0f, 0 }, 0.65f, 0.38f, 1.35f, (Color){ 88, 112, 128, 255 });
    DrawCube((Vector3){ -1.1f, 1.0f, 0 }, 0.4f, 0.32f, 1.25f, (Color){ 58, 72, 86, 255 });
    for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2)
        DrawCube((Vector3){ 1.15f * s, 0.3f, 0.92f * t }, 0.55f, 0.45f, 0.24f, (Color){ 26, 24, 28, 255 });
    for (int s = -1; s <= 1; s += 2) {
        DrawCube((Vector3){ 1.92f, 0.6f, 0.58f * s }, 0.1f, 0.16f, 0.3f, P_BUTTER);
        DrawCube((Vector3){ -1.92f, 0.6f, 0.58f * s }, 0.1f, 0.16f, 0.3f, P_ROSE);
    }
    if (c->kind == C_POLICE) {
        int f = ((int)(world_t * 8) & 1);
        DrawCube((Vector3){ 0, 1.32f, -0.35f }, 0.4f, 0.16f, 0.25f, f ? P_ROSE : P_CREAM);
        DrawCube((Vector3){ 0, 1.32f, 0.35f }, 0.4f, 0.16f, 0.25f, f ? P_SKY : P_ROSE);
    }
    rlPopMatrix();
}

static void draw_person(float x, float z, float yaw, Color shirt, float h) {
    rlPushMatrix();
    rlTranslatef(x, 0, z);
    rlRotatef(yaw * RAD2DEG, 0, 1, 0);
    DrawCube((Vector3){ 0, 0.04f, 0 }, 0.8f, 0.02f, 0.8f, (Color){ 0, 0, 0, 50 });
    DrawCube((Vector3){ 0, h * 0.38f, 0 }, 0.75f, h * 0.5f, 0.55f, shirt);
    DrawCube((Vector3){ 0.1f, h * 0.72f, 0 }, 0.55f, 0.55f, 0.55f, (Color){ 206, 166, 138, 255 });
    DrawCube((Vector3){ 0.36f, h * 0.7f, 0 }, 0.15f, 0.16f, 0.15f, (Color){ 36, 28, 30, 255 });
    rlPopMatrix();
}

static void draw_safe(void) {
    DrawCylinder((Vector3){ safe_x, 2.0f, safe_z }, 2.2f, 3.2f, 4.0f, 16, (Color){ 90, 200, 140, 70 });
    DrawCylinderWires((Vector3){ safe_x, 2.0f, safe_z }, 2.2f, 3.2f, 4.0f, 16, P_MINT);
    DrawCircle3D((Vector3){ safe_x, 0.12f, safe_z }, 3.4f, (Vector3){ 1, 0, 0 }, 90, P_MINT);
}

static void draw_hud(void) {
    c_rect(0, 242, SCREEN_W, 28, P_PLUM);
    c_rect(0, 242, SCREEN_W, 2, P_BUTTER);
    c_text_scale("HP", 6, 245, 1, P_ROSE);
    c_rect(6, 255, 70, 8, (Color){ 30, 24, 32, 255 });
    c_rect(6, 255, 70 * health / 100.0f, 8, health > 35 ? P_ROSE : P_BUTTER);
    c_text_scale(TextFormat("$%d", cash), 82, 248, 2, P_BUTTER);
    c_text_scale(mission ? "REACH THE YARD" : "STEAL A CAR", 188, 250, 1, P_CREAM);
    if (!on_foot) c_text_scale(TextFormat("SPD %d", (int)fabsf(cars[player_car].speed)), 316, 250, 1, P_MINT);
    for (int i = 0; i < 5; i++) {
        c_rect(394 + i * 12, 250, 8, 8, i < wanted ? P_ROSE : (Color){ 54, 44, 56, 255 });
        c_rect_lines(394 + i * 12, 250, 8, 8, 1, P_PLUM2);
    }
    c_text_scale("HEAT", 394, 243, 1, P_ROSE);

    if (msg_t > 0) c_text_center(msg, 240, 42, 12, P_BUTTER);
    if (on_foot) {
        if (nearest_car() >= 0) c_text_center("ENTER TO STEAL", 240, 214, 8, P_MINT);
    } else if (mission == 1) {
        float dx = safe_x - px, dz = safe_z - pz;
        if (dx * dx + dz * dz < 7 * 7) c_text_center("DELIVER", 240, 214, 12, P_MINT);
        else if (fabsf(cars[player_car].speed) < 2.5f) c_text_center("ENTER TO EXIT", 240, 214, 8, P_PLUM2);
    }
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 20, 14, 18, 210 });
        c_rect(120, 82, 240, 108, P_CREAM);
        c_rect_lines(120, 82, 240, 108, 3, P_PLUM);
        c_text_center("WASTED", 240, 98, 28, P_ROSE);
        c_text_center(TextFormat("$%d   JOBS %d", cash, deliveries), 240, 138, 12, P_PLUM);
        c_text_center("R TO RESTART", 240, 162, 8, P_PLUM2);
    }
    if (wanted > 0) {
        int f = ((int)(world_t * 8) & 1);
        c_rect(0, 0, 3, SCREEN_H, f ? P_ROSE : P_SKY);
        c_rect(SCREEN_W - 3, 0, 3, SCREEN_H, f ? P_SKY : P_ROSE);
    }
}

static void draw_radar(void) {
    int ox = 392, oy = 4;
    c_rect(386, 0, 88, 88, (Color){ 15, 12, 18, 220 });
    c_rect_lines(386, 0, 88, 88, 1, P_BUTTER);
    for (int k = 0; k <= 6; k++) {
        int x = ox + (int)(k * CELL / 3.0f), z = oy + (int)(k * CELL / 3.0f);
        c_rect(x, oy, 2, 88, (Color){ 66, 60, 68, 255 });
        c_rect(ox, z, 88, 2, (Color){ 66, 60, 68, 255 });
    }
    for (int i = 0; i < nb; i++) {
        float x = bld[i].x / 3.0f, z = bld[i].z / 3.0f;
        c_rect(ox + (int)x - 1, oy + (int)z - 1, 3, 3, (Color){ 116, 80, 64, 255 });
    }
    c_rect(ox + (int)(safe_x / 3), oy + (int)(safe_z / 3), 3, 3, P_MINT);
    for (int i = 0; i < nc; i++) if (cars[i].alive && cars[i].kind == C_POLICE)
        c_rect(ox + (int)(cars[i].x / 3), oy + (int)(cars[i].z / 3), 2, 2, P_ROSE);
    c_rect(ox + (int)(px / 3), oy + (int)(pz / 3), 2, 2, P_CREAM);
}

void city_kit_draw(void) {
    ensure_assets();

    DrawRectangleGradientV(0, 0, SCREEN_W, 160, (Color){ 92, 74, 104, 255 },
                          (Color){ 238, 170, 146, 255 });
    c_circle(300, 32, 28, P_BUTTER);
    c_circle(292, 26, 11, (Color){ 255, 236, 190, 255 });
    c_rect(60, 34, 48, 8, (Color){ 240, 220, 210, 170 });
    c_rect(72, 26, 26, 8, (Color){ 240, 220, 210, 170 });

    float dist = on_foot ? 5.0f : 9.5f;
    float hgt = on_foot ? 3.0f : 4.8f;
    float tx = px - cosf(pyaw) * dist;
    float tz = pz - sinf(pyaw) * dist;
    float k = fminf(1.0f, 8.0f * (1.0f / 60.0f));
    camx += (tx - camx) * k;
    camy += (hgt - camy) * k;
    camz += (tz - camz) * k;
    if (camx < 1) camx = 1;
    if (camx > WORLD - 1) camx = WORLD - 1;
    if (camz < 1) camz = 1;
    if (camz > WORLD - 1) camz = WORLD - 1;

    Camera3D cam = { 0 };
    cam.position = (Vector3){ camx, camy, camz };
    cam.target = (Vector3){ px + cosf(pyaw) * 4, 1.5f, pz + sinf(pyaw) * 4 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 62;
    cam.projection = CAMERA_PERSPECTIVE;

    BeginMode3D(cam);
    DrawPlane((Vector3){ 90, 0, 90 }, (Vector2){ 180, 180 }, (Color){ 38, 44, 38, 255 });
    draw_roads();
    draw_buildings();
    draw_safe();

    for (int i = 0; i < nc; i++) if (cars[i].alive) draw_car(&cars[i]);
    for (int i = 0; i < np; i++) if (peds[i].alive)
        draw_person(peds[i].x, peds[i].z, peds[i].yaw,
                    peds[i].color == 0 ? P_ROSE : peds[i].color == 1 ? P_LAVENDER : P_BUTTER, 1.55f);
    if (on_foot) draw_person(px, pz, pyaw, P_MINT, 1.7f);

    EndMode3D();

    draw_hud();
    draw_radar();
}

const char *city_kit_hud(void) {
    return TextFormat("$%d   HEAT %d   HP %d", cash, wanted, health);
}
