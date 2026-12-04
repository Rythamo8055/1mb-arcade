#include "tower_kit.h"
#include <math.h>
#include <string.h>

#define GW 12
#define GH 9
#define CELL 30
#define PANEL_X 360
#define NPATH 6
#define MAXEN 40
#define MAXTW 32

typedef struct { float x, y, hp, maxhp, speed, slow; int wp; bool alive, boss; } Enemy;
typedef struct { int gx, gy, type; float cd, flash, tx, ty; } Tower;

static const int path[NPATH][2] = {
    { 0, 1 }, { 8, 1 }, { 8, 4 }, { 2, 4 }, { 2, 7 }, { 11, 7 }
};

static bool blocked[GH][GW], occupied[GH][GW];
static Enemy foes[MAXEN];
static Tower towers[MAXTW];
static int ntowers, gold, base_hp, wave, to_spawn, spawned, sel_type, score;
static float wave_cd, spawn_cd, banner_t, hover_x = -1, hover_y = -1;
static bool wave_active, won, over;

static const int cost[3] = { 50, 80, 60 };
static const float range[3] = { 72, 62, 66 };

static void cell_center(int gx, int gy, float *x, float *y) {
    *x = gx * CELL + CELL * 0.5f;
    *y = gy * CELL + CELL * 0.5f;
}

static void start_wave(void) {
    wave++;
    to_spawn = 4 + wave;
    spawned = 0;
    spawn_cd = 0.25f;
    wave_active = true;
    banner_t = 1.8f;
    c_sfx(SFX_START);
}

static void spawn_enemy(void) {
    bool boss = wave % 5 == 0 && spawned == to_spawn - 1;
    for (int i = 0; i < MAXEN; i++) if (!foes[i].alive) {
        float x, y;
        cell_center(path[0][0], path[0][1], &x, &y);
        foes[i].x = x;
        foes[i].y = y;
        foes[i].wp = 1;
        foes[i].boss = boss;
        foes[i].maxhp = boss ? 210.0f + wave * 55.0f : 26.0f + wave * 11.0f;
        foes[i].hp = foes[i].maxhp;
        foes[i].speed = boss ? 18.0f + wave * 0.7f : 27.0f + wave * 1.05f;
        foes[i].slow = 0;
        foes[i].alive = true;
        return;
    }
}

void tower_kit_init(void) {
    memset(blocked, 0, sizeof blocked);
    memset(occupied, 0, sizeof occupied);
    memset(foes, 0, sizeof foes);
    for (int i = 0; i < NPATH - 1; i++) {
        int x = path[i][0], y = path[i][1];
        int ex = path[i + 1][0], ey = path[i + 1][1];
        int dx = ex > x ? 1 : ex < x ? -1 : 0;
        int dy = ey > y ? 1 : ey < y ? -1 : 0;
        while (x != ex || y != ey) {
            blocked[y][x] = true;
            x += dx; y += dy;
        }
        blocked[ey][ex] = true;
    }
    blocked[path[0][1]][path[0][0]] = true;
    ntowers = 0;
    gold = 140;
    base_hp = 20;
    wave = 0;
    score = 0;
    sel_type = 0;
    wave_active = false;
    won = over = false;
    wave_cd = 8;
    banner_t = 0;
    spawn_cd = 0;
    to_spawn = spawned = 0;
}

static void place_tower(int gx, int gy) {
    if (gx < 0 || gx >= GW || gy < 0 || gy >= GH) { c_sfx(SFX_ERROR); return; }
    if (blocked[gy][gx] || occupied[gy][gx] || ntowers >= MAXTW) { c_sfx(SFX_ERROR); return; }
    if (gold < cost[sel_type]) { c_sfx(SFX_ERROR); return; }
    towers[ntowers++] = (Tower){ gx, gy, sel_type, 0, 0, 0, 0 };
    occupied[gy][gx] = true;
    gold -= cost[sel_type];
    c_sfx(SFX_CONFIRM);
}

static void sell_tower(int gx, int gy) {
    for (int i = 0; i < ntowers; i++) if (towers[i].gx == gx && towers[i].gy == gy) {
        gold += cost[towers[i].type] / 2;
        occupied[gy][gx] = false;
        towers[i] = towers[--ntowers];
        c_sfx(SFX_COIN);
        return;
    }
    c_sfx(SFX_ERROR);
}

static void kill_enemy(Enemy *e) {
    e->alive = false;
    int reward = e->boss ? 50 + wave * 4 : 9 + wave;
    gold += reward;
    score += reward * 10;
    c_sfx(SFX_SCORE);
}

static void damage(Enemy *e, float dmg) {
    if (!e->alive) return;
    e->hp -= dmg;
    if (e->hp <= 0) kill_enemy(e);
}

static void start_build_phase(void) {
    wave_active = false;
    gold += 20 + wave * 6;
    score += 20 + wave * 6;
    if (wave >= 10) {
        won = true;
        score += 1000;
        c_sfx(SFX_LEVEL);
    } else {
        wave_cd = 8;
        c_sfx(SFX_CONFIRM);
    }
}

void tower_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm) tower_kit_init();
        return;
    }
    if (in.restart) { tower_kit_init(); return; }
    if (banner_t > 0) banner_t -= dt;
    hover_x = in.mouse_gx;
    hover_y = in.mouse_gy;

    if (in.one) sel_type = 0;
    if (in.two) sel_type = 1;
    if (in.three) sel_type = 2;

    float mx = in.mouse_gx, my = in.mouse_gy;
    if (in.mouse_left) {
        if (mx >= PANEL_X) {
            for (int i = 0; i < 3; i++) {
                Rectangle b = { PANEL_X + 8, 48.0f + i * 58, 104, 52 };
                if (CheckCollisionPointRec((Vector2){ mx, my }, b)) {
                    sel_type = i;
                    c_sfx(SFX_TICK);
                }
            }
        } else if (mx >= 0 && mx < PANEL_X && my >= 0 && my < SCREEN_H) {
            place_tower((int)mx / CELL, (int)my / CELL);
        }
    }
    if (in.mouse_right && mx >= 0 && mx < PANEL_X && my >= 0 && my < SCREEN_H) {
        sell_tower((int)mx / CELL, (int)my / CELL);
    }

    if (!wave_active && (in.confirm || in.action)) start_wave();

    if (wave_active) {
        if (spawned < to_spawn) {
            spawn_cd -= dt;
            if (spawn_cd <= 0) {
                spawn_enemy();
                spawned++;
                spawn_cd = wave > 6 ? 0.62f : 0.95f;
            }
        }
        bool any = false;
        for (int i = 0; i < MAXEN; i++) if (foes[i].alive) any = true;
        if (spawned >= to_spawn && !any) start_build_phase();
    } else if (!won) {
        wave_cd -= dt;
        if (wave_cd <= 0) start_wave();
    }

    for (int i = 0; i < MAXEN; i++) if (foes[i].alive) {
        Enemy *e = &foes[i];
        if (e->slow > 0) e->slow -= dt;
        int tx = path[e->wp][0], ty = path[e->wp][1];
        float cx, cy;
        cell_center(tx, ty, &cx, &cy);
        float dx = cx - e->x, dy = cy - e->y;
        float d = sqrtf(dx * dx + dy * dy);
        float sp = e->speed * (e->slow > 0 ? 0.5f : 1.0f);
        if (d <= sp * dt + 1.0f) {
            e->x = cx; e->y = cy;
            e->wp++;
            if (e->wp >= NPATH) {
                e->alive = false;
                base_hp -= e->boss ? 3 : 1;
                c_shake(3);
                c_sfx(SFX_HIT);
                if (base_hp <= 0) {
                    base_hp = 0;
                    over = true;
                    c_sfx(SFX_GAME_OVER);
                }
            }
        } else {
            e->x += dx / d * sp * dt;
            e->y += dy / d * sp * dt;
        }
    }

    if (over) return;

    for (int t = 0; t < ntowers; t++) {
        Tower *tw = &towers[t];
        if (tw->flash > 0) tw->flash -= dt;
        tw->cd -= dt;
        if (tw->cd > 0) continue;
        float cx, cy;
        cell_center(tw->gx, tw->gy, &cx, &cy);
        Enemy *best = NULL;
        int best_wp = -1;
        for (int i = 0; i < MAXEN; i++) if (foes[i].alive) {
            float dx = foes[i].x - cx, dy = foes[i].y - cy;
            if (dx * dx + dy * dy > range[tw->type] * range[tw->type]) continue;
            if (foes[i].wp > best_wp) { best_wp = foes[i].wp; best = &foes[i]; }
        }
        if (!best) continue;
        tw->tx = best->x; tw->ty = best->y;
        tw->flash = 0.12f;
        if (tw->type == 0) {
            damage(best, 15);
            tw->cd = 0.55f;
        } else if (tw->type == 1) {
            float bx = best->x, by = best->y;
            for (int i = 0; i < MAXEN; i++) if (foes[i].alive) {
                float dx = foes[i].x - bx, dy = foes[i].y - by;
                if (dx * dx + dy * dy <= 24 * 24)
                    damage(&foes[i], &foes[i] == best ? 18 : 10);
            }
            tw->cd = 1.0f;
        } else {
            damage(best, 6);
            if (best->alive) best->slow = 1.5f;
            tw->cd = 0.8f;
        }
        c_sfx(tw->type == 2 ? SFX_TICK : SFX_HIT);
    }
}

static Color tower_color(int type) {
    return type == 0 ? P_BUTTER : type == 1 ? P_PEACH : P_SKY;
}

static void draw_tower(float x, float y, int type, float angle, bool ghost) {
    unsigned char a = ghost ? 110 : 255;
    Color c = tower_color(type);
    Color base = P_LAVENDER, edge = P_PLUM2, core = P_CREAM;
    c.r = (unsigned char)(c.r * a / 255);
    c.g = (unsigned char)(c.g * a / 255);
    c.b = (unsigned char)(c.b * a / 255);
    c.a = a;
    base.a = a; edge.a = a; core.a = a;
    c_rect(x - 11, y - 8, 22, 18, (Color){ 61, 47, 66, ghost ? 25 : 70 });
    c_rect(x - 10, y - 10, 20, 20, base);
    c_rect_lines(x - 10, y - 10, 20, 20, 1, edge);
    c_circle(x, y - 2, 7, c);
    c_circle(x, y - 2, 3, core);
    c_line(x, y - 2, x + cosf(angle) * 13, y - 2 + sinf(angle) * 13, edge);
}

void tower_kit_draw(void) {
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) {
        c_rect(x * CELL, y * CELL, CELL, CELL, (x + y) & 1 ? P_MINT : P_SAGE);
        c_rect_lines(x * CELL, y * CELL, CELL, CELL, 1, (Color){ 61, 47, 66, 18 });
        if (blocked[y][x] && !(x == 11 && y == 7) && !(x == 0 && y == 1)) {
            c_rect(x * CELL + 1, y * CELL + 1, CELL - 2, CELL - 2, P_CREAM2);
            c_rect(x * CELL + 3, y * CELL + 3, CELL - 6, CELL - 6, (Color){ 240, 227, 211, 255 });
            c_circle(x * CELL + CELL * 0.5f, y * CELL + CELL * 0.5f, 3, P_PEACH);
        }
    }

    // Spawn arch.
    c_rect(1, 31, 24, 28, P_ROSE);
    c_rect(5, 37, 16, 22, P_PLUM);
    c_rect(7, 41, 12, 18, P_PLUM2);

    // Base castle.
    c_rect(11 * CELL + 2, 7 * CELL + 6, 26, 22, P_PLUM);
    c_rect(11 * CELL + 5, 7 * CELL + 9, 20, 17, P_CREAM);
    for (int i = 0; i < 3; i++) c_rect(11 * CELL + 4 + i * 8, 7 * CELL + 2, 6, 7, P_PLUM);
    c_rect(11 * CELL + 13, 7 * CELL + 2, 2, 9, P_PLUM2);
    c_rect(11 * CELL + 15, 7 * CELL + 2, 8, 5, P_MINT);

    for (int i = 0; i < ntowers; i++) {
        Tower *tw = &towers[i];
        float cx, cy;
        cell_center(tw->gx, tw->gy, &cx, &cy);
        float ang = tw->flash > 0 ? atan2f(tw->ty - (cy - 2), tw->tx - cx) : -1.570796f;
        draw_tower(cx, cy, tw->type, ang, false);
        if (tw->flash > 0) {
            Color c = tower_color(tw->type);
            c.a = (unsigned char)(255 * (tw->flash / 0.12f));
            DrawLineEx((Vector2){ cx, cy - 2 }, (Vector2){ tw->tx, tw->ty }, 2, c);
            c_circle(tw->tx, tw->ty, 4, c);
        }
    }

    for (int i = 0; i < MAXEN; i++) if (foes[i].alive) {
        Enemy *e = &foes[i];
        float r = e->boss ? 12.0f : 8.0f;
        c_circle(e->x, e->y + 2, r + 1, (Color){ 61, 47, 66, 60 });
        c_circle(e->x, e->y, r, e->boss ? P_LAVENDER : P_ROSE);
        c_rect(e->x - r * 0.45f, e->y - 3, 3, 3, P_PLUM);
        c_rect(e->x + r * 0.2f, e->y - 3, 3, 3, P_PLUM);
        c_rect(e->x - 4, e->y + 4, 8, 2, P_PLUM2);
        c_rect(e->x - r, e->y - r - 7, r * 2, 3, P_PLUM2);
        c_rect(e->x - r, e->y - r - 7, r * 2 * (e->hp / e->maxhp), 3,
               e->boss ? P_BUTTER : P_MINT);
        if (e->boss) {
            c_rect(e->x - 5, e->y - r - 5, 10, 4, P_BUTTER);
            c_rect(e->x - 6, e->y - r - 2, 12, 2, P_BUTTER);
        }
        if (e->slow > 0) c_circle(e->x, e->y, r + 3, (Color){ 168, 216, 201, 90 });
    }

    // Build hover.
    float mx = hover_x, my = hover_y;
    if (mx > 2 && mx < PANEL_X && my > 2 && my < SCREEN_H) {
        int gx = (int)mx / CELL, gy = (int)my / CELL;
        if (!blocked[gy][gx] && !occupied[gy][gx]) {
            float cx, cy;
            cell_center(gx, gy, &cx, &cy);
            c_rect_lines(gx * CELL + 1, gy * CELL + 1, CELL - 2, CELL - 2, 2, P_MINT);
            c_circle(cx, cy, range[sel_type], (Color){ 255, 248, 238, 18 });
            DrawCircleLines((int)cx, (int)cy, range[sel_type], (Color){ 255, 248, 238, 110 });
            draw_tower(cx, cy, sel_type, -1.570796f, true);
            if (gold < cost[sel_type]) c_rect_lines(gx * CELL + 1, gy * CELL + 1, CELL - 2, CELL - 2, 2, P_ROSE);
        } else {
            c_rect_lines(gx * CELL + 1, gy * CELL + 1, CELL - 2, CELL - 2, 2, P_ROSE);
        }
    }

    // Panel.
    c_rect(PANEL_X, 0, SCREEN_W - PANEL_X, SCREEN_H, P_CREAM);
    c_rect(PANEL_X, 0, 2, SCREEN_H, P_PLUM);
    c_text_scale("TOWERS", PANEL_X + 10, 10, 2, P_PLUM);
    for (int i = 0; i < 3; i++) {
        Rectangle b = { PANEL_X + 8, 48.0f + i * 58, 104, 52 };
        bool on = i == sel_type;
        c_rect(b.x, b.y, b.width, b.height, on ? P_PEACH : P_CREAM2);
        c_rect_lines(b.x, b.y, b.width, b.height, on ? 2 : 1, on ? P_PLUM : P_PLUM2);
        draw_tower(b.x + 20, b.y + 26, i, -1.570796f, false);
        c_text_scale(i == 0 ? "ARROW" : i == 1 ? "SPLASH" : "FROST",
                     b.x + 34, b.y + 8, 1, P_PLUM);
        c_text_scale(TextFormat("%d", cost[i]), b.x + 34, b.y + 22, 1, P_ROSE);
        c_text_scale("GOLD", b.x + 34, b.y + 34, 1, P_PLUM2);
    }
    if (!wave_active) {
        c_text_scale(TextFormat("WAVE IN %ds", (int)(wave_cd + 0.99f)), PANEL_X + 8, 220, 1, P_PLUM);
    }
    c_text_scale("1 2 3 PICK", PANEL_X + 8, 232, 1, P_PLUM2);
    c_text_scale("CLICK PLOT", PANEL_X + 8, 244, 1, P_PLUM2);
    c_text_scale("RMB SELL", PANEL_X + 8, 256, 1, P_PLUM2);

    if (banner_t > 0) {
        c_rect(104, 6, 152, 22, P_CREAM);
        c_rect_lines(104, 6, 152, 22, 2, P_PLUM);
        c_text_center(TextFormat("WAVE %d", wave), 180, 10, 12, P_ROSE);
    }

    if (won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 136, 80, 272, 110, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 136, 80, 272, 110, 3, P_PLUM);
        c_text_center("GARDEN DEFENDED", SCREEN_W * 0.5f, 96, 24, P_SAGE);
        c_text_center(TextFormat("SCORE %d", score), SCREEN_W * 0.5f, 136, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 156, 8, P_PLUM2);
    }
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 128, 84, 256, 100, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 128, 84, 256, 100, 3, P_PLUM);
        c_text_center("BASE OVERRUN", SCREEN_W * 0.5f, 100, 24, P_ROSE);
        c_text_center(TextFormat("WAVE %d   SCORE %d", wave, score), SCREEN_W * 0.5f, 140, 12, P_PLUM);
        c_text_center("R TO TRY AGAIN", SCREEN_W * 0.5f, 158, 8, P_PLUM2);
    }
}

const char *tower_kit_hud(void) {
    return TextFormat("WAVE %d/10   GOLD %d   BASE %d", wave, gold, base_hp);
}
