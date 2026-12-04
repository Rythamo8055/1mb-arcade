#include "fps_kit.h"
#include <math.h>
#include <string.h>

#define MW 32
#define MH 32
#define TEX 64
#define VW 480
#define VH 240
#define MAXE 12
#define MAXI 8
#define MAXP 8
#define MAXD 32

enum {
    T_BRICK = 1, T_TECH, T_STONE, T_DOOR, T_FLOOR, T_CEIL
};

enum {
    S_HUSK0, S_HUSK1, S_SPIT0, S_SPIT1, S_BRUTE0, S_BRUTE1,
    S_HEALTH, S_ARMOR, S_AMMO, S_PORTAL, S_ORB
};

typedef struct { float x, y; int type, hp, maxhp; float anim, fire, hurt; bool alive; } Enemy;
typedef struct { float x, y; int type; bool taken; } Item;
typedef struct { float x, y, vx, vy, life; bool alive; } Orb;

static unsigned char map[MW * MH];
static int level, health, armor, ammo, kills;
static float px, py, ang, bob_t, fire_cd, fire_t, hurt_t, intro_t, pickup_t;
static bool over, won, show_map;
static float start_x, start_y, exit_x, exit_y;

static Enemy enemies[MAXE];
static int nenemies;
static Item items[MAXI];
static int nitems;
static Orb orbs[MAXP];

static unsigned char tex[7][TEX * TEX * 4];
static unsigned char spr[11][32 * 48 * 4];
static bool assets_ready;

static Image vimg;
static Texture2D vtex;
static unsigned char *fb;
static bool vid_ready;
static float zbuf[VW];

static const char *floor_names[3] = { "FOUNDRY", "CATACOMB", "HELLGATE" };

static unsigned hash3(int x, int y, int z) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)z * 1442695040u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static void tpx(int t, int x, int y, int r, int g, int b) {
    unsigned char *p = &tex[t][(y * TEX + x) * 4];
    p[0] = (unsigned char)r; p[1] = (unsigned char)g; p[2] = (unsigned char)b; p[3] = 255;
}

static void gen_textures(void) {
    for (int y = 0; y < TEX; y++) for (int x = 0; x < TEX; x++) {
        int n = (int)(hash3(x, y, 1) & 63);
        int row = y / 16, off = (row & 1) * 8;
        int mortar = (y % 16 < 2) || ((x + off) % 16 < 2);
        int r = 104 + n / 6, g = 48 + n / 9, b = 40 + n / 10;
        if (mortar) { r = 34; g = 28; b = 30; }
        else if (y % 16 == 2 || (x + off) % 16 == 2) { r += 26; g += 12; b += 8; }
        if ((hash3(x, y, 7) & 127) == 0) { r /= 2; g /= 2; b /= 2; }
        tpx(T_BRICK, x, y, r, g, b);

        n = (int)(hash3(x, y, 2) & 47);
        int panel = ((x / 8) + (y / 8)) & 1;
        int seam = (x % 8 < 1) || (y % 8 < 1);
        r = 46 + panel * 10 + n / 8; g = 52 + panel * 10 + n / 8; b = 62 + panel * 10 + n / 9;
        if (seam) { r = 16; g = 18; b = 24; }
        if (x % 8 == 3 && y % 8 == 3) { r = 118; g = 138; b = 112; }
        if (y % 16 == 6 && x % 16 < 3) { r = 150; g = 44; b = 40; }
        tpx(T_TECH, x, y, r, g, b);

        n = (int)(hash3(x, y, 3) & 63);
        row = y / 16; off = (row & 1) * 12;
        mortar = (y % 16 < 2) || ((x + off) % 16 < 2);
        r = 78 + n / 7; g = 74 + n / 8; b = 72 + n / 8;
        if (mortar) { r = 32; g = 30; b = 34; }
        if ((hash3(x, y, 9) & 191) == 0) { r = 28; g = 24; b = 28; }
        tpx(T_STONE, x, y, r, g, b);

        r = 62 + (y % 16 < 2 ? -30 : 0); g = 54; b = 32;
        if (x % 16 < 1) { r = 24; g = 22; b = 20; }
        if (y > 29 && y < 35) { r = 182; g = 154; b = 58; }
        if (x > 36 && x < 40 && y > 8 && y < 12) { r = 180; g = 38; b = 34; }
        tpx(T_DOOR, x, y, r, g, b);

        n = (int)(hash3(x, y, 5) & 31);
        int grid = (x % 16 < 1) || (y % 16 < 1);
        r = 52 + n / 5; g = 42 + n / 7; b = 38 + n / 8;
        if (grid) { r = 24; g = 22; b = 24; }
        if (((x / 16) + (y / 16)) & 1) { r += 7; g += 3; }
        tpx(T_FLOOR, x, y, r, g, b);

        n = (int)(hash3(x, y, 6) & 31);
        grid = (x % 8 < 1) || (y % 8 < 1);
        r = 30 + n / 5; g = 28 + n / 6; b = 38 + n / 5;
        if (grid) { r = 14; g = 13; b = 18; }
        if (x % 16 == 5 && y % 16 == 5) { r = 90; g = 74; b = 48; }
        tpx(T_CEIL, x, y, r, g, b);
    }
}

static void sp_put(int s, int x, int y, int r, int g, int b, int a) {
    if (x < 0 || x >= 32 || y < 0 || y >= 48) return;
    unsigned char *p = &spr[s][(y * 32 + x) * 4];
    p[0] = (unsigned char)r; p[1] = (unsigned char)g; p[2] = (unsigned char)b; p[3] = (unsigned char)a;
}

static void sp_rect(int s, int x, int y, int w, int h, int r, int g, int b) {
    for (int yy = 0; yy < h; yy++) for (int xx = 0; xx < w; xx++) sp_put(s, x + xx, y + yy, r, g, b, 255);
}

static void sp_circle(int s, int cx, int cy, int rad, int r, int g, int b) {
    for (int y = -rad; y <= rad; y++) for (int x = -rad; x <= rad; x++)
        if (x * x + y * y <= rad * rad) sp_put(s, cx + x, cy + y, r, g, b, 255);
}

static void gen_sprites(void) {
    memset(spr, 0, sizeof spr);
    for (int f = 0; f < 2; f++) {
        int s = S_HUSK0 + f, o = f * 2;
        sp_rect(s, 10, 15, 12, 19, 88, 44, 50);
        sp_rect(s, 8, 14, 16, 4, 120, 52, 48);
        sp_rect(s, 11, 4, 10, 10, 190, 166, 136);
        sp_rect(s, 13, 7, 2, 2, 210, 54, 48);
        sp_rect(s, 18, 7, 2, 2, 210, 54, 48);
        sp_rect(s, 14, 11, 4, 2, 46, 30, 32);
        sp_rect(s, 5, 18, 3, 12, 142, 108, 86);
        sp_rect(s, 24, 18, 3, 12, 142, 108, 86);
        sp_rect(s, 3, 28, 3, 4, 198, 176, 138);
        sp_rect(s, 26, 28, 3, 4, 198, 176, 138);
        sp_rect(s, 11 + o, 34, 4, 12, 62, 34, 38);
        sp_rect(s, 18 - o, 34, 4, 12, 62, 34, 38);
        sp_rect(s, 9, 20, 2, 2, 176, 72, 64);
        sp_rect(s, 21, 20, 2, 2, 176, 72, 64);

        s = S_SPIT0 + f; o = f * 2;
        sp_rect(s, 7, 17, 18, 20, 64, 84, 56);
        sp_rect(s, 10, 6, 12, 11, 104, 118, 68);
        sp_circle(s, 16, 26, 9, 74, 96, 62);
        sp_rect(s, 12, 9, 2, 2, 196, 190, 76);
        sp_rect(s, 19, 9, 2, 2, 196, 190, 76);
        sp_rect(s, 12, 13, 8, 3, 34, 26, 30);
        sp_rect(s, 13, 14, 6, 1, 176, 70, 58);
        sp_rect(s, 4, 18, 4, 14, 82, 102, 62);
        sp_rect(s, 24, 18, 4, 14, 82, 102, 62);
        sp_rect(s, 10 + o, 36, 4, 10, 54, 70, 46);
        sp_rect(s, 19 - o, 36, 4, 10, 54, 70, 46);
        sp_rect(s, 9, 23, 3, 3, 118, 136, 76);

        s = S_BRUTE0 + f; o = f * 2;
        sp_rect(s, 6, 14, 20, 24, 86, 68, 58);
        sp_rect(s, 9, 3, 14, 12, 118, 96, 78);
        sp_rect(s, 7, 0, 3, 6, 148, 124, 96);
        sp_rect(s, 22, 0, 3, 6, 148, 124, 96);
        sp_rect(s, 12, 7, 3, 2, 220, 54, 42);
        sp_rect(s, 19, 7, 3, 2, 220, 54, 42);
        sp_rect(s, 3, 17, 5, 18, 104, 82, 68);
        sp_rect(s, 25, 17, 5, 18, 104, 82, 68);
        sp_rect(s, 2, 33, 7, 5, 148, 124, 96);
        sp_rect(s, 24, 33, 7, 5, 148, 124, 96);
        sp_rect(s, 9 + o, 38, 6, 10, 62, 52, 48);
        sp_rect(s, 20 - o, 38, 6, 10, 62, 52, 48);
        sp_rect(s, 12, 15, 10, 3, 56, 44, 42);
        sp_rect(s, 15, 18, 4, 7, 142, 118, 92);
    }

    sp_rect(S_HEALTH, 9, 17, 14, 14, 220, 206, 182);
    sp_rect(S_HEALTH, 14, 19, 4, 10, 206, 54, 48);
    sp_rect(S_HEALTH, 10, 22, 12, 4, 206, 54, 48);
    sp_rect(S_ARMOR, 9, 17, 14, 15, 54, 86, 132);
    sp_rect(S_ARMOR, 12, 19, 8, 9, 94, 142, 182);
    sp_rect(S_ARMOR, 15, 20, 2, 6, 210, 230, 230);
    sp_rect(S_AMMO, 8, 20, 16, 12, 174, 142, 54);
    sp_rect(S_AMMO, 10, 22, 12, 3, 226, 196, 96);
    for (int i = 0; i < 4; i++) sp_rect(S_AMMO, 10 + i * 3, 26, 2, 4, 70, 62, 34);

    for (int y = 0; y < 48; y++) for (int x = 6; x < 26; x++) {
        int edge = (x < 9 || x > 22 || y < 2 || y > 45);
        int n = (int)(hash3(x, y, 4) & 31);
        int r = edge ? 118 + n : 22 + n / 2;
        int g = edge ? 220 : 118 + n;
        int b = edge ? 190 : 88 + n;
        sp_put(S_PORTAL, x, y, r, g, b, edge ? 220 : 150 + n);
    }
    sp_circle(S_ORB, 16, 24, 6, 210, 240, 190);
    sp_circle(S_ORB, 16, 24, 3, 110, 210, 130);
}

static unsigned mrng;
static int mrnd(int n) {
    mrng = mrng * 1664525u + 1013904223u;
    return (int)((mrng >> 8) % (unsigned)n);
}

static void carve(int x, int y, int w, int h) {
    for (int yy = y; yy < y + h; yy++) for (int xx = x; xx < x + w; xx++)
        if (xx > 0 && xx < MW - 1 && yy > 0 && yy < MH - 1) map[yy * MW + xx] = 0;
}

static void generate_map(void) {
    mrng = 0x9e3779b9u ^ (unsigned)(level + 1) * 0x85ebca6bu;
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++)
        map[y * MW + x] = (unsigned char)(1 + hash3(x, y, level + 3) % 3);

    int rx[8], ry[8], rw[8], rh[8];
    int nr = 5 + level;
    for (int r = 0; r < nr; r++) {
        int w = 4 + mrnd(5), h = 4 + mrnd(4);
        int x = 2 + mrnd(MW - w - 4), y = 2 + mrnd(MH - h - 4);
        rx[r] = x; ry[r] = y; rw[r] = w; rh[r] = h;
        carve(x, y, w, h);
        if (r) {
            int ax = rx[r - 1] + rw[r - 1] / 2, ay = ry[r - 1] + rh[r - 1] / 2;
            int bx = x + w / 2, by = y + h / 2;
            int x0 = ax < bx ? ax : bx, x1 = ax > bx ? ax : bx;
            int y0 = ay < by ? ay : by, y1 = ay > by ? ay : by;
            for (int t = x0; t <= x1; t++) map[ay * MW + t] = 0;
            for (int t = y0; t <= y1; t++) map[t * MW + bx] = 0;
        }
    }

    start_x = rx[0] + rw[0] * 0.5f; start_y = ry[0] + rh[0] * 0.5f;
    exit_x = rx[nr - 1] + rw[nr - 1] * 0.5f;
    exit_y = ry[nr - 1] + rh[nr - 1] * 0.5f;

    nenemies = 0;
    int need = 5 + level * 2;
    for (int i = 0; i < need && nenemies < MAXE; i++) {
        int r = 1 + mrnd(nr - 1);
        int x = rx[r] + 1 + mrnd(rw[r] - 2);
        int y = ry[r] + 1 + mrnd(rh[r] - 2);
        if (map[y * MW + x] || (x == (int)start_x && y == (int)start_y)) continue;
        Enemy *e = &enemies[nenemies++];
        int roll = mrnd(10);
        e->type = (level >= 2 && roll < 2) ? 2 : (roll < 5 ? 1 : 0);
        e->x = x + 0.5f; e->y = y + 0.5f;
        e->maxhp = e->hp = e->type == 2 ? 9 : e->type == 1 ? 4 : 2;
        e->anim = 0; e->fire = 0.6f + mrnd(8) * 0.1f; e->hurt = 0; e->alive = true;
    }

    nitems = 0;
    int ni = 3 + level;
    for (int i = 0; i < ni && nitems < MAXI; i++) {
        int r = 1 + mrnd(nr - 1);
        int x = rx[r] + 1 + mrnd(rw[r] - 2);
        int y = ry[r] + 1 + mrnd(rh[r] - 2);
        if (map[y * MW + x]) continue;
        items[nitems].x = x + 0.5f; items[nitems].y = y + 0.5f;
        items[nitems].type = i % 3; items[nitems].taken = false; nitems++;
    }

    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (map[y * MW + x]) {
        map[y * MW + x] = (unsigned char)(1 + hash3(x, y, level + 11) % 3);
        if (hash3(x, y, level + 23) % 29 == 0) map[y * MW + x] = T_DOOR;
    }
}

static void load_level(int n) {
    level = n;
    generate_map();
    px = start_x; py = start_y;
    ang = atan2f(exit_y - py, exit_x - px);
    bob_t = 0; fire_cd = 0; fire_t = 0; hurt_t = 0; pickup_t = 0; intro_t = 2.6f;
    over = won = false;
    show_map = false;
    for (int i = 0; i < MAXP; i++) orbs[i].alive = false;
}

void fps_kit_init(void) {
    if (!assets_ready) {
        gen_textures();
        gen_sprites();
        assets_ready = true;
    }
    health = 100;
    armor = 0;
    ammo = 24;
    kills = 0;
    level = 0;
    load_level(0);
}

static bool wall_at(float x, float y) {
    int ix = (int)x, iy = (int)y;
    if (ix < 0 || ix >= MW || iy < 0 || iy >= MH) return true;
    return map[iy * MW + ix] != 0;
}

static bool blocked(float x, float y) {
    float r = 0.22f;
    return wall_at(x - r, y - r) || wall_at(x + r, y - r) ||
           wall_at(x - r, y + r) || wall_at(x + r, y + r);
}

static bool visible(float x0, float y0, float x1, float y1) {
    float dx = x1 - x0, dy = y1 - y0;
    int steps = (int)(fmaxf(fabsf(dx), fabsf(dy)) * 10.0f);
    if (steps < 1) steps = 1;
    for (int i = 1; i < steps; i++) {
        float t = (float)i / steps;
        if (wall_at(x0 + dx * t, y0 + dy * t)) return false;
    }
    return true;
}

static void damage_player(int d) {
    int a = armor > 0 ? d / 2 : 0;
    if (a > armor) a = armor;
    armor -= a;
    health -= d - a;
    hurt_t = 0.36f;
    c_shake(2.5f);
    c_sfx(SFX_HIT);
    if (health <= 0) {
        health = 0;
        over = true;
        c_sfx(SFX_GAME_OVER);
    }
}

static void spawn_orb(Enemy *e) {
    for (int i = 0; i < MAXP; i++) if (!orbs[i].alive) {
        float dx = px - e->x, dy = py - e->y;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < 0.1f) d = 0.1f;
        orbs[i].x = e->x; orbs[i].y = e->y;
        orbs[i].vx = dx / d * 2.3f; orbs[i].vy = dy / d * 2.3f;
        orbs[i].life = 5; orbs[i].alive = true;
        return;
    }
}

static void fire(void) {
    if (ammo <= 0) { c_sfx(SFX_ERROR); fire_cd = 0.3f; return; }
    ammo--;
    fire_cd = 0.38f;
    fire_t = 0.12f;
    c_sfx(SFX_HIT);
    c_shake(1.2f);
    int best = -1;
    float bd = 1e9f;
    for (int i = 0; i < nenemies; i++) if (enemies[i].alive) {
        float dx = enemies[i].x - px, dy = enemies[i].y - py;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < 0.15f || d > 18.0f) continue;
        float a = atan2f(dy, dx);
        float diff = a - ang;
        while (diff > 3.1415926f) diff -= 6.2831853f;
        while (diff < -3.1415926f) diff += 6.2831853f;
        if (fabsf(diff) > 0.11f) continue;
        if (!visible(px, py, enemies[i].x, enemies[i].y)) continue;
        if (d < bd) { bd = d; best = i; }
    }
    if (best >= 0) {
        Enemy *e = &enemies[best];
        e->hp -= 2;
        e->hurt = 0.18f;
        c_sfx(SFX_SCORE);
        if (e->hp <= 0) {
            e->alive = false;
            kills++;
            c_sfx(SFX_COIN);
        }
    }
}

static void next_level(void) {
    if (level >= 2) {
        won = true;
        c_sfx(SFX_LEVEL);
        return;
    }
    health += 20; if (health > 100) health = 100;
    ammo += 8; if (ammo > 60) ammo = 60;
    level++;
    load_level(level);
    c_sfx(SFX_LEVEL);
}

static void update_enemies(float dt) {
    for (int i = 0; i < nenemies; i++) {
        Enemy *e = &enemies[i];
        if (!e->alive) continue;
        if (e->hurt > 0) e->hurt -= dt;
        e->anim += dt;
        float dx = px - e->x, dy = py - e->y;
        float d = sqrtf(dx * dx + dy * dy);
        if (visible(e->x, e->y, px, py) && d < 14.0f) {
            float sp = e->type == 2 ? 0.55f : e->type == 1 ? 0.72f : 0.95f;
            if (e->type == 1) {
                if (d > 2.2f) {
                    float nx = e->x + dx / d * sp * dt;
                    float ny = e->y + dy / d * sp * dt;
                    if (!blocked(nx, e->y)) e->x = nx;
                    if (!blocked(e->x, ny)) e->y = ny;
                }
                if (e->fire <= 0 && d < 9.0f) { spawn_orb(e); e->fire = 1.7f; }
            } else {
                if (d > 0.85f) {
                    float nx = e->x + dx / d * sp * dt;
                    float ny = e->y + dy / d * sp * dt;
                    if (!blocked(nx, e->y)) e->x = nx;
                    if (!blocked(e->x, ny)) e->y = ny;
                } else if (e->fire <= 0) {
                    damage_player(e->type == 2 ? 13 : 7);
                    e->fire = 1.1f;
                }
            }
        }
        e->fire -= dt;
    }
}

static void update_orbs(float dt) {
    for (int i = 0; i < MAXP; i++) if (orbs[i].alive) {
        orbs[i].x += orbs[i].vx * dt;
        orbs[i].y += orbs[i].vy * dt;
        orbs[i].life -= dt;
        if (orbs[i].life <= 0 || wall_at(orbs[i].x, orbs[i].y)) { orbs[i].alive = false; continue; }
        float dx = orbs[i].x - px, dy = orbs[i].y - py;
        if (dx * dx + dy * dy < 0.16f) {
            orbs[i].alive = false;
            damage_player(8);
        }
    }
}

static void update_items(void) {
    for (int i = 0; i < nitems; i++) if (!items[i].taken) {
        float dx = items[i].x - px, dy = items[i].y - py;
        if (dx * dx + dy * dy < 0.30f) {
            items[i].taken = true;
            if (items[i].type == 0) health += 25;
            else if (items[i].type == 1) armor += 25;
            else ammo += 8;
            if (health > 100) health = 100;
            if (armor > 100) armor = 100;
            if (ammo > 60) ammo = 60;
            pickup_t = 0.8f;
            c_sfx(SFX_COIN);
        }
    }
}

void fps_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm) fps_kit_init();
        return;
    }
    if (in.restart) { fps_kit_init(); return; }
    if (in.h_key) show_map = !show_map;
    if (intro_t > 0) intro_t -= dt;
    if (fire_cd > 0) fire_cd -= dt;
    if (fire_t > 0) fire_t -= dt;
    if (hurt_t > 0) hurt_t -= dt;
    if (pickup_t > 0) pickup_t -= dt;

    float turn = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    ang += turn * 2.6f * dt;
    float fwd = (in.up ? 1 : 0) - (in.down ? 1 : 0);
    if (fwd) {
        float nx = px + cosf(ang) * fwd * 2.1f * dt;
        float ny = py + sinf(ang) * fwd * 2.1f * dt;
        if (!blocked(nx, py)) px = nx;
        if (!blocked(px, ny)) py = ny;
        bob_t += dt * 10;
    } else bob_t += dt * 2;

    if ((in.action_down || in.mouse_down) && fire_cd <= 0) fire();

    update_enemies(dt);
    update_orbs(dt);
    update_items();

    float dx = exit_x - px, dy = exit_y - py;
    if (dx * dx + dy * dy < 1.25f && in.confirm) next_level();
}

static void put(int x, int y, int r, int g, int b) {
    if (x < 0 || x >= VW || y < 0 || y >= VH) return;
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    if (r < 0) r = 0;
    if (g < 0) g = 0;
    if (b < 0) b = 0;
    unsigned char *p = &fb[(y * VW + x) * 4];
    p[0] = (unsigned char)r; p[1] = (unsigned char)g; p[2] = (unsigned char)b; p[3] = 255;
}

static void render_world(void) {
    float dirX = cosf(ang), dirY = sinf(ang);
    float planeX = -dirY * 0.66f, planeY = dirX * 0.66f;
    float horizon = VH * 0.5f + sinf(bob_t) * 2.0f;
    float flash = fire_t > 0 ? 1.16f : 1.0f;
    for (int x = 0; x < VW; x++) {
        float cam = 2.0f * x / VW - 1.0f;
        float rx = dirX + planeX * cam;
        float ry = dirY + planeY * cam;

        for (int y = 0; y < VH; y++) {
            float p = y - horizon;
            if (fabsf(p) < 0.8f) { put(x, y, 18, 15, 20); continue; }
            float row = (0.5f * VH) / fabsf(p);
            if (row > 38) row = 38;
            float wx = px + rx * row, wy = py + ry * row;
            int t = p < 0 ? T_CEIL : T_FLOOR;
            int tx = ((int)(wx * TEX)) & (TEX - 1);
            int ty = ((int)(wy * TEX)) & (TEX - 1);
            unsigned char *c = &tex[t][(ty * TEX + tx) * 4];
            float l = (1.0f / (1.0f + row * 0.11f)) * flash;
            if (p < 0) l *= 0.72f;
            if (l < 0.12f) l = 0.12f;
            put(x, y, (int)(c[0] * l), (int)(c[1] * l), (int)(c[2] * l));
        }

        int mx = (int)px, my = (int)py;
        float ddx = fabsf(rx) < 0.0001f ? 10000.0f : fabsf(1.0f / rx);
        float ddy = fabsf(ry) < 0.0001f ? 10000.0f : fabsf(1.0f / ry);
        int sx = rx < 0 ? -1 : 1, sy = ry < 0 ? -1 : 1;
        float sdx = rx < 0 ? (px - mx) * ddx : (mx + 1.0f - px) * ddx;
        float sdy = ry < 0 ? (py - my) * ddy : (my + 1.0f - py) * ddy;
        int side = 0;
        for (int steps = 0; steps < 96; steps++) {
            if (sdx < sdy) { sdx += ddx; mx += sx; side = 0; }
            else { sdy += ddy; my += sy; side = 1; }
            if (mx < 0 || mx >= MW || my < 0 || my >= MH) break;
            if (map[my * MW + mx]) break;
        }
        float perp = side == 0 ? (mx - px + (1 - sx) * 0.5f) / rx
                               : (my - py + (1 - sy) * 0.5f) / ry;
        if (perp < 0.05f) perp = 0.05f;
        zbuf[x] = perp;
        int cell = (mx >= 0 && mx < MW && my >= 0 && my < MH) ? map[my * MW + mx] : 1;
        if (cell <= 0) cell = 1;
        int lineH = (int)(VH / perp);
        if (lineH > VH * 4) lineH = VH * 4;
        int ds = (int)(horizon - lineH * 0.5f);
        int de = ds + lineH;
        float wallX = side == 0 ? py + perp * ry : px + perp * rx;
        wallX -= floorf(wallX);
        int tx = (int)(wallX * TEX);
        if ((side == 0 && rx > 0) || (side == 1 && ry < 0)) tx = TEX - tx - 1;
        float l = (1.0f / (1.0f + perp * 0.13f)) * flash;
        if (side) l *= 0.68f;
        if (l < 0.12f) l = 0.12f;
        for (int y = ds; y < de; y++) {
            if (y < 0 || y >= VH) continue;
            int ty = (int)((y - ds) * TEX / lineH);
            if (ty < 0) ty = 0;
            if (ty >= TEX) ty = TEX - 1;
            unsigned char *c = &tex[cell][(ty * TEX + tx) * 4];
            put(x, y, (int)(c[0] * l), (int)(c[1] * l), (int)(c[2] * l));
        }
    }
}

typedef struct { float d; int kind, idx; } Drawable;

static void render_billboards(float dirX, float dirY, float planeX, float planeY, float horizon) {
    Drawable list[MAXD];
    int n = 0;
    for (int i = 0; i < nenemies; i++) if (enemies[i].alive) {
        float dx = enemies[i].x - px, dy = enemies[i].y - py;
        list[n++] = (Drawable){ dx * dx + dy * dy, 0, i };
    }
    for (int i = 0; i < nitems; i++) if (!items[i].taken) {
        float dx = items[i].x - px, dy = items[i].y - py;
        list[n++] = (Drawable){ dx * dx + dy * dy, 1, i };
    }
    {
        float dx = exit_x - px, dy = exit_y - py;
        list[n++] = (Drawable){ dx * dx + dy * dy, 2, 0 };
    }
    for (int i = 0; i < MAXP; i++) if (orbs[i].alive) {
        float dx = orbs[i].x - px, dy = orbs[i].y - py;
        list[n++] = (Drawable){ dx * dx + dy * dy, 3, i };
    }
    for (int i = 1; i < n; i++) {
        Drawable key = list[i];
        int j = i - 1;
        while (j >= 0 && list[j].d < key.d) { list[j + 1] = list[j]; j--; }
        list[j + 1] = key;
    }
    float invDet = 1.0f / (planeX * dirY - dirX * planeY);
    for (int k = 0; k < n; k++) {
        float sx, sy, scale;
        int sprite, tint = 0;
        if (list[k].kind == 0) {
            Enemy *e = &enemies[list[k].idx];
            sx = e->x; sy = e->y;
            scale = e->type == 2 ? 1.15f : e->type == 1 ? 0.95f : 0.86f;
            int f = ((int)(e->anim * 4)) & 1;
            if (e->hurt > 0) { f = 1; tint = 1; }
            sprite = e->type * 2 + f;
        } else if (list[k].kind == 1) {
            sx = items[list[k].idx].x; sy = items[list[k].idx].y;
            scale = 0.32f; sprite = 6 + items[list[k].idx].type;
        } else if (list[k].kind == 2) {
            sx = exit_x; sy = exit_y; scale = 1.15f; sprite = S_PORTAL;
        } else {
            sx = orbs[list[k].idx].x; sy = orbs[list[k].idx].y;
            scale = 0.20f; sprite = S_ORB;
        }
        float ox = sx - px, oy = sy - py;
        float tx = invDet * (dirY * ox - dirX * oy);
        float ty = invDet * (-planeY * ox + planeX * oy);
        if (ty < 0.18f) continue;
        int sh = (int)(VH / ty * scale);
        if (sh < 2) continue;
        if (sh > VH * 3) sh = VH * 3;
        int sw = sh * 2 / 3;
        if (sw < 1) sw = 1;
        int cx = (int)((VW * 0.5f) * (1.0f + tx / ty));
        int x0 = cx - sw / 2;
        int y0 = (int)(horizon - sh * 0.5f + sh * 0.14f);
        if (list[k].kind == 3) y0 = (int)(horizon - sh * 0.5f);
        float light = 1.0f / (1.0f + ty * 0.12f);
        if (light < 0.15f) light = 0.15f;
        for (int x = x0; x < x0 + sw; x++) {
            if (x < 0 || x >= VW) continue;
            if (ty >= zbuf[x]) continue;
            int tx2 = (x - x0) * 32 / sw;
            for (int y = y0; y < y0 + sh; y++) {
                if (y < 0 || y >= VH) continue;
                int ty2 = (y - y0) * 48 / sh;
                if (tx2 < 0 || tx2 >= 32 || ty2 < 0 || ty2 >= 48) continue;
                unsigned char *c = &spr[sprite][(ty2 * 32 + tx2) * 4];
                if (c[3] < 40) continue;
                int r = (int)(c[0] * light), g = (int)(c[1] * light), b = (int)(c[2] * light);
                if (tint) { r = (r + 190) / 2; g /= 2; b /= 2; }
                put(x, y, r, g, b);
            }
        }
    }
}

static void ensure_view(void) {
    if (vid_ready) return;
    vimg = GenImageColor(VW, VH, BLACK);
    fb = (unsigned char *)vimg.data;
    vtex = LoadTextureFromImage(vimg);
    SetTextureFilter(vtex, TEXTURE_FILTER_POINT);
    vid_ready = true;
}

static void draw_weapon(void) {
    int bob = (int)(sinf(bob_t) * 2.0f);
    int rec = fire_t > 0 ? 4 : 0;
    int y = bob + rec;

    // Forearms converge on the pump.
    DrawTriangle((Vector2){ 190, 240 }, (Vector2){ 226, 202 }, (Vector2){ 212, 240 }, P_PEACH);
    DrawTriangle((Vector2){ 290, 240 }, (Vector2){ 254, 202 }, (Vector2){ 268, 240 }, P_PEACH);
    c_line(206, 240, 226, 208, P_ROSE);
    c_line(274, 240, 254, 208, P_ROSE);

    // Wooden stock and receiver.
    c_rect(222, 206 + y, 36, 34, (Color){ 58, 34, 28, 255 });
    c_rect(226, 210 + y, 28, 26, (Color){ 86, 50, 38, 255 });
    c_rect(229, 216 + y, 22, 2, P_PEACH);
    c_rect(229, 224 + y, 18, 2, P_PEACH);
    c_rect(218, 196 + y, 44, 12, P_PLUM);
    c_rect(220, 198 + y, 40, 3, P_PLUM2);

    // Twin barrels.
    c_rect(228, 164 + y, 8, 34, P_PLUM2);
    c_rect(244, 164 + y, 8, 34, P_PLUM2);
    c_rect(229, 166 + y, 2, 30, P_LAVENDER);
    c_rect(245, 166 + y, 2, 30, P_LAVENDER);
    c_rect(226, 158 + y, 28, 6, P_CREAM2);
    c_rect(228, 156 + y, 24, 4, P_PLUM);
    c_rect(231, 152 + y, 2, 6, P_BUTTER);

    // Pump and hands.
    c_rect(218, 188 + y, 44, 8, P_CREAM2);
    c_rect(220, 190 + y, 40, 2, P_BUTTER);
    c_rect(210, 196 + y, 18, 16, P_PEACH);
    c_rect(252, 196 + y, 18, 16, P_PEACH);
    c_rect(214, 200 + y, 10, 3, P_ROSE);
    c_rect(256, 200 + y, 10, 3, P_ROSE);

    // Crosshair.
    c_rect(239, 116, 2, 12, (Color){ 245, 238, 220, 180 });
    c_rect(234, 121, 12, 2, (Color){ 245, 238, 220, 180 });

    if (fire_t > 0) {
        c_circle(240, 152 + y, 11, P_BUTTER);
        c_circle(240, 152 + y, 5, P_CREAM);
        c_line(240, 152 + y, 240 + 24, 140 + y, P_BUTTER);
        c_line(240, 152 + y, 240 - 22, 142 + y, P_BUTTER);
        c_line(240, 152 + y, 240, 130 + y, P_CREAM);
    }
}

static void draw_status(void) {
    c_rect(0, 240, VW, 30, P_PLUM);
    c_rect(0, 240, VW, 2, P_BUTTER);
    c_rect(0, 268, VW, 2, P_PLUM2);
    c_text_scale("HEALTH", 6, 243, 1, P_ROSE);
    c_text_scale(TextFormat("%d", health), 6, 251, 2, P_CREAM);
    c_text_scale("ARMOR", 64, 243, 1, P_SKY);
    c_text_scale(TextFormat("%d", armor), 64, 251, 2, P_CREAM);
    c_text_scale("AMMO", 120, 243, 1, P_BUTTER);
    c_text_scale(TextFormat("%d", ammo), 120, 251, 2, P_CREAM);

    c_rect(182, 244, 22, 22, P_PEACH);
    c_rect_lines(182, 244, 22, 22, 1, P_PLUM2);
    c_rect(186, 249, 3, 3, P_PLUM);
    c_rect(197, 249, 3, 3, P_PLUM);
    if (health > 40) c_rect(187, 258, 12, 2, P_ROSE);
    else c_rect(187, 260, 12, 2, P_ROSE);

    c_text_scale("LV", 214, 243, 1, P_MINT);
    c_text_scale(TextFormat("%d", level + 1), 214, 251, 2, P_CREAM);
    c_text_scale("KILLS", 260, 243, 1, P_ROSE);
    c_text_scale(TextFormat("%d", kills), 260, 251, 2, P_CREAM);
    c_text_scale("H MAP", 408, 251, 1, P_PLUM2);
}

static void draw_minimap(void) {
    if (!show_map) return;
    int ox = 392, oy = 6, cs = 2;
    c_rect(386, 2, 88, 88, (Color){ 12, 10, 16, 210 });
    c_rect_lines(386, 2, 88, 88, 1, P_BUTTER);
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (map[y * MW + x])
        c_rect(ox + x * cs, oy + y * cs, cs, cs, (Color){ 108, 88, 78, 255 });
    c_rect(ox + (int)px * cs, oy + (int)py * cs, 2, 2, P_CREAM);
    c_rect(ox + (int)exit_x * cs, oy + (int)exit_y * cs, 2, 2, P_MINT);
}

static void draw_overlays(void) {
    if (intro_t > 0) {
        c_text_center(TextFormat("LEVEL %d", level + 1), VW * 0.5f, 18, 16, P_BUTTER);
        c_text_center(floor_names[level], VW * 0.5f, 38, 12, P_CREAM);
        c_text_center("FIND THE EXIT", VW * 0.5f, 56, 8, P_PLUM2);
    }
    float dx = exit_x - px, dy = exit_y - py;
    if (dx * dx + dy * dy < 1.25f) c_text_center("ENTER TO DESCEND", VW * 0.5f, 210, 8, P_MINT);
    if (hurt_t > 0) c_rect(0, 0, VW, VH, (Color){ 170, 24, 24, (unsigned char)(hurt_t * 240) });
    if (pickup_t > 0) c_text_center("PICKED UP", VW * 0.5f, 200, 8, P_MINT);
    if (over) {
        c_rect(0, 0, VW, VH, (Color){ 18, 12, 18, 210 });
        c_rect(132, 78, 216, 100, P_CREAM);
        c_rect_lines(132, 78, 216, 100, 3, P_PLUM);
        c_text_center("YOU DIED", VW * 0.5f, 94, 24, P_ROSE);
        c_text_center(TextFormat("KILLS %d", kills), VW * 0.5f, 130, 12, P_PLUM);
        c_text_center("R TO RESTART", VW * 0.5f, 152, 8, P_PLUM2);
    }
    if (won) {
        c_rect(0, 0, VW, VH, (Color){ 18, 12, 18, 210 });
        c_rect(120, 78, 240, 100, P_CREAM);
        c_rect_lines(120, 78, 240, 100, 3, P_PLUM);
        c_text_center("HELL CLEARED", VW * 0.5f, 94, 20, P_MINT);
        c_text_center(TextFormat("KILLS %d", kills), VW * 0.5f, 130, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", VW * 0.5f, 152, 8, P_PLUM2);
    }
}

void fps_kit_draw(void) {
    ensure_view();

    float dirX = cosf(ang), dirY = sinf(ang);
    float planeX = -dirY * 0.66f, planeY = dirX * 0.66f;
    float horizon = VH * 0.5f + sinf(bob_t) * 2.0f;

    render_world();
    render_billboards(dirX, dirY, planeX, planeY, horizon);

    UpdateTexture(vtex, fb);
    DrawTexture(vtex, 0, 0, WHITE);

    draw_weapon();
    draw_status();
    draw_minimap();
    draw_overlays();
}

const char *fps_kit_hud(void) {
    return TextFormat("HP %d   ARM %d   AMMO %d   LV %d", health, armor, ammo, level + 1);
}
