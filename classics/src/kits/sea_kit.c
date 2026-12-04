#include "sea_kit.h"
#include <string.h>

#define W 10
#define H 10
#define CELL 22
#define OX1 18
#define OX2 250
#define OY 30

static const int slen[5] = { 5, 4, 3, 3, 2 };
static unsigned char own[W][H], enemy[W][H];
static unsigned char own_shot[W][H], enemy_shot[W][H];
static int own_hits[5], enemy_hits[5], own_alive, enemy_alive;
static int turn, last_hx, last_hy;
static float cpu_t, msg_t;
static bool over, won;

static bool place_fleet(unsigned char g[W][H]) {
    memset(g, 0, W * H);
    for (int s = 0; s < 5; s++) {
        for (int tries = 0; tries < 200; tries++) {
            int dir = core_rnd() & 1;
            int x = core_rnd() % (dir ? W - slen[s] + 1 : W);
            int y = core_rnd() % (dir ? H : H - slen[s] + 1);
            bool ok = true;
            for (int k = 0; k < slen[s]; k++) {
                int nx = x + (dir ? k : 0), ny = y + (dir ? 0 : k);
                if (g[nx][ny]) { ok = false; break; }
            }
            if (!ok) continue;
            for (int k = 0; k < slen[s]; k++) {
                int nx = x + (dir ? k : 0), ny = y + (dir ? 0 : k);
                g[nx][ny] = (unsigned char)(s + 1);
            }
            break;
        }
    }
    for (int x = 0; x < W; x++) for (int y = 0; y < H; y++)
        if (g[x][y] == 0) { /* water */ }
    return true;
}

static void reset_shots(void) {
    memset(own_shot, 0, sizeof own_shot);
    memset(enemy_shot, 0, sizeof enemy_shot);
    memset(own_hits, 0, sizeof own_hits);
    memset(enemy_hits, 0, sizeof enemy_hits);
    own_alive = enemy_alive = 5;
    turn = 0;
    last_hx = last_hy = -1;
    cpu_t = msg_t = 0;
    over = won = false;
}

void sea_kit_init(void) {
    place_fleet(own);
    place_fleet(enemy);
    reset_shots();
}

static bool fire(unsigned char grid[W][H], unsigned char shots[W][H], int hits[5],
                 int *alive, int x, int y) {
    if (shots[x][y]) return false;
    if (grid[x][y]) {
        shots[x][y] = 2;
        int s = grid[x][y] - 1;
        hits[s]++;
        if (hits[s] == slen[s]) {
            (*alive)--;
            msg_t = 1.2f;
            c_sfx(SFX_SCORE);
        } else c_sfx(SFX_HIT);
        return true;
    }
    shots[x][y] = 1;
    c_sfx(SFX_TICK);
    return true;
}

static bool cpu_pick(int *x, int *y) {
    if (last_hx >= 0 && own_shot[last_hx][last_hy] == 2) {
        int nx[4], ny[4], n = 0;
        if (last_hx > 0 && !own_shot[last_hx - 1][last_hy]) { nx[n] = last_hx - 1; ny[n++] = last_hy; }
        if (last_hx < W - 1 && !own_shot[last_hx + 1][last_hy]) { nx[n] = last_hx + 1; ny[n++] = last_hy; }
        if (last_hy > 0 && !own_shot[last_hx][last_hy - 1]) { nx[n] = last_hx; ny[n++] = last_hy - 1; }
        if (last_hy < H - 1 && !own_shot[last_hx][last_hy + 1]) { nx[n] = last_hx; ny[n++] = last_hy + 1; }
        if (n) { int k = core_rnd() % n; *x = nx[k]; *y = ny[k]; return true; }
    }
    for (int i = 0; i < 300; i++) {
        int a = core_rnd() % W, b = core_rnd() % H;
        if (!own_shot[a][b]) { *x = a; *y = b; return true; }
    }
    return false;
}

void sea_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) sea_kit_init();
        return;
    }
    if (in.restart) { sea_kit_init(); return; }
    if (msg_t > 0) msg_t -= dt;

    if (turn == 1) {
        cpu_t -= dt;
        if (cpu_t > 0) return;
        int x, y;
        if (!cpu_pick(&x, &y)) return;
        bool hit = own[x][y] != 0;
        fire(own, own_shot, own_hits, &own_alive, x, y);
        last_hx = hit ? x : -1;
        last_hy = hit ? y : -1;
        if (own_alive <= 0) { over = true; won = false; c_sfx(SFX_GAME_OVER); return; }
        turn = 0;
        return;
    }

    if (in.mouse_left && in.mouse_gx >= OX2 && in.mouse_gx < OX2 + W * CELL &&
        in.mouse_gy >= OY && in.mouse_gy < OY + H * CELL) {
        int x = (int)(in.mouse_gx - OX2) / CELL;
        int y = (int)(in.mouse_gy - OY) / CELL;
        if (!enemy_shot[x][y]) {
            fire(enemy, enemy_shot, enemy_hits, &enemy_alive, x, y);
            if (enemy_alive <= 0) { over = true; won = true; c_sfx(SFX_LEVEL); return; }
            turn = 1;
            cpu_t = 0.65f;
        }
    }
}

static void draw_board(int ox, unsigned char grid[W][H], unsigned char shots[W][H],
                       int hits[5], bool reveal) {
    c_rect(ox - 2, OY - 2, W * CELL + 4, H * CELL + 4, P_CREAM);
    c_rect_lines(ox - 2, OY - 2, W * CELL + 4, H * CELL + 4, 2, P_PLUM);
    for (int x = 0; x < W; x++) for (int y = 0; y < H; y++) {
        float cx = ox + x * CELL, cy = OY + y * CELL;
        int ship = grid[x][y];
        bool sunk = ship && hits[ship - 1] == slen[ship - 1];
        c_rect(cx, cy, CELL, CELL, (x + y) & 1 ? P_SKY : P_LAVENDER);
        if (reveal && ship) {
            c_rect(cx + 2, cy + 2, CELL - 4, CELL - 4, sunk ? P_PEACH : P_CREAM);
            c_rect_lines(cx + 2, cy + 2, CELL - 4, CELL - 4, 1, P_PLUM2);
        } else if (!reveal && sunk) {
            c_rect(cx + 2, cy + 2, CELL - 4, CELL - 4, P_PEACH);
            c_rect_lines(cx + 2, cy + 2, CELL - 4, CELL - 4, 1, P_PLUM2);
        }
        if (shots[x][y] == 1) c_circle(cx + CELL * 0.5f, cy + CELL * 0.5f, 3, P_CREAM);
        if (shots[x][y] == 2) {
            c_rect(cx + 5, cy + 5, CELL - 10, 3, P_ROSE);
            c_rect(cx + 5, cy + CELL - 8, CELL - 10, 3, P_ROSE);
            c_rect(cx + CELL * 0.5f - 2, cy + 5, 3, CELL - 10, P_ROSE);
        }
        c_rect_lines(cx, cy, CELL, CELL, 1, (Color){ 61, 47, 66, 35 });
    }
}

void sea_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_text_center("YOUR FLEET", OX1 + W * CELL * 0.5f, 16, 8, P_PLUM);
    c_text_center("ENEMY WATERS", OX2 + W * CELL * 0.5f, 16, 8, P_PLUM);
    draw_board(OX1, own, own_shot, own_hits, true);
    draw_board(OX2, enemy, enemy_shot, enemy_hits, false);

    if (msg_t > 0) {
        c_rect(182, 256, 116, 12, P_CREAM);
        c_text_center("SHIP DOWN", 240, 257, 8, P_ROSE);
    }
    if (turn == 1) c_text_center("CPU FIRING", 240, 256, 8, P_PLUM2);

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 128, 88, 256, 92, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 128, 88, 256, 92, 3, P_PLUM);
        c_text_center(won ? "SEA CLEARED" : "FLEET LOST", SCREEN_W * 0.5f, 104, 24,
                      won ? P_SAGE : P_ROSE);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 148, 8, P_PLUM2);
    }
}

const char *sea_kit_hud(void) {
    return TextFormat("YOUR FLEET %d   ENEMY %d   %s", own_alive, enemy_alive,
                      over ? (won ? "WIN" : "LOSS") : turn == 0 ? "YOUR TURN" : "CPU");
}
