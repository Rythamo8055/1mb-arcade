#include "checkers_kit.h"
#include <string.h>

#define B 8
#define CELL 30
#define OX 120
#define OY 15

typedef struct { signed char sx, sy, tx, ty, cx, cy; } Move;

static unsigned char bd[B][B];
static int turn, selx, sely, cpu_t;
static int cx[2] = { 4, 4 }, cy[2] = { 4, 4 };
static bool over, won;

static bool red(int v) { return v == 1 || v == 2; }
static bool cream(int v) { return v == 3 || v == 4; }
static bool mine_side(int v, int side) { return side == 0 ? red(v) : cream(v); }

static void collect(int side, Move *m, int *n) {
    *n = 0;
    for (int y = 0; y < B; y++) for (int x = 0; x < B; x++) {
        int p = bd[y][x];
        if (!mine_side(p, side)) continue;
        int dirs[2] = { -1, 1 };
        for (int di = 0; di < 2; di++) {
            int dy = dirs[di];
            if (p == 1 && dy > 0) continue;
            if (p == 3 && dy < 0) continue;
            int dxs[2] = { -1, 1 };
            for (int dj = 0; dj < 2; dj++) {
                int dx = dxs[dj];
                int nx = x + dx, ny = y + dy;
                int bx = x + dx * 2, by = y + dy * 2;
                if (bx >= 0 && bx < B && by >= 0 && by < B && bd[by][bx] == 0 &&
                    bd[ny][nx] && !mine_side(bd[ny][nx], side)) {
                    m[*n] = (Move){ x, y, bx, by, nx, ny };
                    (*n)++;
                }
            }
        }
    }
    if (*n) return;
    for (int y = 0; y < B; y++) for (int x = 0; x < B; x++) {
        int p = bd[y][x];
        if (!mine_side(p, side)) continue;
        int dirs[2] = { -1, 1 };
        for (int di = 0; di < 2; di++) {
            int dy = dirs[di];
            if (p == 1 && dy > 0) continue;
            if (p == 3 && dy < 0) continue;
            int dxs[2] = { -1, 1 };
            for (int dj = 0; dj < 2; dj++) {
                int dx = dxs[dj];
                int nx = x + dx, ny = y + dy;
                if (nx >= 0 && nx < B && ny >= 0 && ny < B && bd[ny][nx] == 0) {
                    m[*n] = (Move){ x, y, nx, ny, 0, 0 };
                    (*n)++;
                }
            }
        }
    }
}

static bool further_capture(int x, int y, int side) {
    int p = bd[y][x];
    if (!mine_side(p, side)) return false;
    int dirs[2] = { -1, 1 };
    for (int di = 0; di < 2; di++) {
        int dy = dirs[di];
        if (p == 1 && dy > 0) continue;
        if (p == 3 && dy < 0) continue;
        for (int dx = -1; dx <= 1; dx += 2) {
            int nx = x + dx, ny = y + dy, bx = x + dx * 2, by = y + dy * 2;
            if (bx >= 0 && bx < B && by >= 0 && by < B && bd[by][bx] == 0 &&
                bd[ny][nx] && !mine_side(bd[ny][nx], side)) return true;
        }
    }
    return false;
}

static int counts(int side) {
    int n = 0;
    for (int y = 0; y < B; y++) for (int x = 0; x < B; x++)
        if (mine_side(bd[y][x], side)) n++;
    return n;
}

static void finish_turn(void) {
    turn ^= 1;
    selx = sely = -1;
    Move m[64];
    int n;
    collect(turn, m, &n);
    if (n == 0) {
        over = true;
        won = turn == 1;
        c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
    } else if (!core_two_player()) cpu_t = 0.55f;
    else cpu_t = 0;
}

static void apply(Move m) {
    int p = bd[m.sy][m.sx];
    bd[m.sy][m.sx] = 0;
    if (m.cx || m.cy) {
        bd[m.cy][m.cx] = 0;
        c_sfx(SFX_HIT);
    } else c_sfx(SFX_MOVE);
    bd[m.ty][m.tx] = (unsigned char)p;
    if (p == 1 && m.ty == 0) { bd[m.ty][m.tx] = 2; c_sfx(SFX_LEVEL); }
    if (p == 3 && m.ty == 7) { bd[m.ty][m.tx] = 4; c_sfx(SFX_LEVEL); }
    if ((m.cx || m.cy) && further_capture(m.tx, m.ty, turn)) {
        selx = m.tx; sely = m.ty;
        cx[turn] = m.tx; cy[turn] = m.ty;
        if (!core_two_player()) cpu_t = 0.4f;
        return;
    }
    finish_turn();
}

void checkers_kit_init(void) {
    memset(bd, 0, sizeof bd);
    for (int y = 0; y < 3; y++) for (int x = 0; x < B; x++)
        if ((x + y) & 1) bd[y][x] = 3;
    for (int y = 5; y < 8; y++) for (int x = 0; x < B; x++)
        if ((x + y) & 1) bd[y][x] = 1;
    turn = 0; selx = sely = -1; cpu_t = 0; over = won = false;
    cx[0] = cx[1] = 4; cy[0] = cy[1] = 4;
}

void checkers_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) checkers_kit_init();
        return;
    }
    if (in.restart) { checkers_kit_init(); return; }

    if (turn == 1) {
        cpu_t -= dt;
        if (cpu_t > 0) return;
        Move m[64];
        int n;
        collect(1, m, &n);
        if (n == 0) { finish_turn(); return; }
        int pick = -1, best = -100;
        for (int i = 0; i < n; i++) {
            if (selx >= 0 && (m[i].sx != selx || m[i].sy != sely)) continue;
            int sc = (m[i].cx || m[i].cy) ? 10 : 0;
            if (m[i].ty == 7) sc += 4;
            sc += m[i].ty;
            if (sc > best) { best = sc; pick = i; }
        }
        if (pick < 0) pick = 0;
        apply(m[pick]);
        return;
    }

    if (core_two_player()) {
        Input pi = turn == 0 ? in : core_p2_input();
        int side = turn;
        if (pi.left_pressed) cx[side] = (cx[side] + B - 1) % B;
        if (pi.right_pressed) cx[side] = (cx[side] + 1) % B;
        if (pi.up_pressed) cy[side] = (cy[side] + B - 1) % B;
        if (pi.down_pressed) cy[side] = (cy[side] + 1) % B;
        if (pi.action || pi.confirm) {
            int x = cx[side], y = cy[side];
            if (selx >= 0) {
                Move m[64];
                int n;
                collect(side, m, &n);
                for (int i = 0; i < n; i++) if (m[i].sx == selx && m[i].sy == sely &&
                                                m[i].tx == x && m[i].ty == y) {
                    apply(m[i]);
                    return;
                }
            }
            if (mine_side(bd[y][x], side)) {
                if (selx >= 0 && further_capture(selx, sely, side)) return;
                selx = x; sely = y;
                c_sfx(SFX_TICK);
            } else if (selx >= 0) selx = sely = -1;
        }
        return;
    }

    if (in.mouse_left && in.mouse_gx >= OX && in.mouse_gx < OX + B * CELL &&
        in.mouse_gy >= OY && in.mouse_gy < OY + B * CELL) {
        int x = (int)(in.mouse_gx - OX) / CELL;
        int y = (int)(in.mouse_gy - OY) / CELL;
        if (selx >= 0) {
            Move m[64];
            int n;
            collect(0, m, &n);
            for (int i = 0; i < n; i++) if (m[i].sx == selx && m[i].sy == sely &&
                                            m[i].tx == x && m[i].ty == y) {
                apply(m[i]);
                return;
            }
        }
        if (red(bd[y][x])) {
            if (selx >= 0 && further_capture(selx, sely, 0)) return;
            selx = x; sely = y;
            c_sfx(SFX_TICK);
        } else if (selx >= 0) {
            selx = sely = -1;
        }
    }
}

static void draw_piece(float cx, float cy, int p, bool selected) {
    Color c = red(p) ? P_ROSE : P_CREAM;
    Color edge = red(p) ? P_PLUM : P_PEACH;
    c_circle(cx, cy + 2, 12, (Color){ 61, 47, 66, 55 });
    c_circle(cx, cy, 12, edge);
    c_circle(cx, cy - 1, 9, c);
    c_circle(cx - 3, cy - 5, 3, (Color){ 255, 248, 238, 120 });
    if (p == 2 || p == 4) {
        c_rect(cx - 5, cy - 2, 10, 2, P_BUTTER);
        c_rect(cx - 3, cy - 6, 2, 4, P_BUTTER);
        c_rect(cx + 1, cy - 6, 2, 4, P_BUTTER);
    }
    if (selected) c_rect_lines(cx - 14, cy - 14, 28, 28, 2, P_MINT);
}

void checkers_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(OX - 5, OY - 5, B * CELL + 10, B * CELL + 10, P_CREAM);
    c_rect_lines(OX - 5, OY - 5, B * CELL + 10, B * CELL + 10, 3, P_PLUM);
    for (int y = 0; y < B; y++) for (int x = 0; x < B; x++) {
        float cx = OX + x * CELL, cy = OY + y * CELL;
        c_rect(cx, cy, CELL, CELL, (x + y) & 1 ? P_PLUM2 : P_CREAM2);
        if (bd[y][x]) draw_piece(cx + CELL * 0.5f, cy + CELL * 0.5f, bd[y][x],
                                 (turn == 0 || core_two_player()) && selx == x && sely == y);
    }

    if (core_two_player()) {
        int p = turn;
        c_rect_lines(OX + cx[p] * CELL + 1, OY + cy[p] * CELL + 1, CELL - 2, CELL - 2,
                     2, p == 0 ? P_ROSE : P_MINT);
    }

    if ((turn == 0 || core_two_player()) && selx >= 0) {
        Move m[64];
        int n;
        collect(core_two_player() ? turn : 0, m, &n);
        for (int i = 0; i < n; i++) if (m[i].sx == selx && m[i].sy == sely) {
            float tx = OX + m[i].tx * CELL + CELL * 0.5f;
            float ty = OY + m[i].ty * CELL + CELL * 0.5f;
            c_circle(tx, ty, 5, (m[i].cx || m[i].cy) ? P_ROSE : P_MINT);
        }
    }

    bool two = core_two_player();
    int pn = counts(0), cn = counts(1);
    c_text_scale(two ? "P1" : "YOU", 24, 70, 2, P_PLUM);
    c_text_center(TextFormat("%d", pn), 58, 94, 28, P_ROSE);
    c_text_scale(two ? "P2" : "CPU", 396, 70, 2, P_PLUM);
    c_text_center(TextFormat("%d", cn), 424, 94, 28, P_SKY);
    c_text_center(two ? (turn == 0 ? "P1 TURN" : "P2 TURN") : (turn == 0 ? "YOUR TURN" : "CPU"),
                  58, 145, 8, P_PLUM2);
    c_text_center(over ? (won ? (two ? "P1 WINS" : "YOU WIN") : (two ? "P2 WINS" : "CPU WINS")) : "",
                  424, 145, 8, won ? P_SAGE : P_ROSE);

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 124, 88, 248, 92, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 124, 88, 248, 92, 3, P_PLUM);
        bool two = core_two_player();
        c_text_center(won ? (two ? "P1 WINS" : "CROWN CHASE WON") : (two ? "P2 WINS" : "CPU WINS"),
                      SCREEN_W * 0.5f, 104, 24, won ? P_SAGE : P_ROSE);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 148, 8, P_PLUM2);
    }
}

const char *checkers_kit_hud(void) {
    int pn = counts(0), cn = counts(1);
    bool two = core_two_player();
    if (two) return TextFormat("P1 %d   P2 %d   %s", pn, cn,
                               over ? (won ? "P1 WINS" : "P2 WINS") : turn == 0 ? "P1 TURN" : "P2 TURN");
    return TextFormat("YOU %d   CPU %d   %s", pn, cn,
                      over ? (won ? "WIN" : "LOSS") : turn == 0 ? "YOUR TURN" : "CPU");
}
