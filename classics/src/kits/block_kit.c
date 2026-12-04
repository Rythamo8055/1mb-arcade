#include "block_kit.h"
#include <stdio.h>
#include <string.h>

// Block Drop — Tetris Guideline core:
// 10x20, 7-bag, SRS rotation/kicks, hold, ghost, next 5, 0.5s lock delay,
// Guideline base scoring with Back-to-Back and Combo.
// v1 does not include T-spin recognition / perfect clears; see RULES.md.

#define BW 10
#define BH 20
#define CELL 13
#define OX 70
#define OY 5
#define PANEL_X 220
#define PANEL_Y 5
#define PANEL_W 190
#define PANEL_H 260

static unsigned char board[BH][BW];
static int ptype, prot, px, py;
static int next[5];
static int hold_type = -1;
static bool hold_used;
static int bag[7], bag_i = 7;
static int score, lines, level, combo;
static bool b2b, over;
static float fall_t, lock_t;
static int lock_resets;
static float flash_t;

static uint8_t shape[7][4][4][4];
static const int psize[7] = { 4, 3, 3, 2, 3, 3, 3 };

static const char *BASE[7][4] = {
    { "....", "####", "....", "...." }, // I
    { "#..", "###", "..." },             // J
    { "..#", "###", "..." },             // L
    { "##", "##" },                      // O
    { ".##", "##.", "..." },            // S
    { ".#.", "###", "..." },            // T
    { "##.", ".##", "..." },            // Z
};

// SRS kicks in screen coordinates (y down). Order:
// 0->1, 1->0, 1->2, 2->1, 2->3, 3->2, 3->0, 0->3
static const int K_JLSTZ[8][5][2] = {
    { {0,0}, {-1,0}, {-1,-1}, {0,2}, {-1,2} },
    { {0,0}, {1,0}, {1,1}, {0,-2}, {1,-2} },
    { {0,0}, {1,0}, {1,1}, {0,-2}, {1,-2} },
    { {0,0}, {-1,0}, {-1,-1}, {0,2}, {-1,2} },
    { {0,0}, {1,0}, {1,-1}, {0,2}, {1,2} },
    { {0,0}, {-1,0}, {-1,1}, {0,-2}, {-1,-2} },
    { {0,0}, {-1,0}, {-1,1}, {0,-2}, {-1,-2} },
    { {0,0}, {1,0}, {1,-1}, {0,2}, {1,2} },
};
static const int K_I[8][5][2] = {
    { {0,0}, {-2,0}, {1,0}, {-2,1}, {1,-2} },
    { {0,0}, {2,0}, {-1,0}, {2,-1}, {-1,2} },
    { {0,0}, {-1,0}, {2,0}, {-1,-2}, {2,1} },
    { {0,0}, {1,0}, {-2,0}, {1,2}, {-2,-1} },
    { {0,0}, {2,0}, {-1,0}, {2,-1}, {-1,2} },
    { {0,0}, {-2,0}, {1,0}, {-2,1}, {1,-2} },
    { {0,0}, {1,0}, {-2,0}, {1,2}, {-2,-1} },
    { {0,0}, {-1,0}, {2,0}, {-1,-2}, {2,1} },
};

static void build_shapes(void) {
    memset(shape, 0, sizeof shape);
    for (int t = 0; t < 7; t++) {
        int n = psize[t];
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++)
            shape[t][0][y][x] = BASE[t][y][x] == '#';
        for (int r = 1; r < 4; r++) {
            if (t == 3) { memcpy(shape[t][r], shape[t][0], sizeof shape[t][0]); continue; }
            for (int y = 0; y < n; y++) for (int x = 0; x < n; x++)
                shape[t][r][x][n - 1 - y] = shape[t][r - 1][y][x];
        }
    }
}

static void bag_refill(void) {
    for (int i = 0; i < 7; i++) bag[i] = i;
    for (int i = 6; i > 0; i--) {
        int j = (int)(core_rnd() % (unsigned)(i + 1));
        int t = bag[i]; bag[i] = bag[j]; bag[j] = t;
    }
    bag_i = 0;
}

static int bag_next(void) {
    if (bag_i >= 7) bag_refill();
    return bag[bag_i++];
}

static void fill_next(void) {
    for (int i = 0; i < 5; i++) if (next[i] < 0) next[i] = bag_next();
}

static bool valid_at(int t, int r, int x, int y) {
    int n = psize[t];
    for (int yy = 0; yy < n; yy++) for (int xx = 0; xx < n; xx++) {
        if (!shape[t][r][yy][xx]) continue;
        int bx = x + xx, by = y + yy;
        if (bx < 0 || bx >= BW || by >= BH) return false;
        if (by >= 0 && board[by][bx]) return false;
    }
    return true;
}

static bool valid(void) { return valid_at(ptype, prot, px, py); }

static void lock_piece(void) {
    int n = psize[ptype];
    bool above = false;
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        if (!shape[ptype][prot][y][x]) continue;
        int bx = px + x, by = py + y;
        if (by < 0) { above = true; continue; }
        if (by < BH && bx >= 0 && bx < BW) board[by][bx] = (unsigned char)(ptype + 1);
    }
    if (above) { over = true; return; }

    int cleared = 0;
    for (int y = BH - 1; y >= 0; y--) {
        bool full = true;
        for (int x = 0; x < BW; x++) if (!board[y][x]) { full = false; break; }
        if (!full) continue;
        cleared++;
        for (int yy = y; yy > 0; yy--) memcpy(board[yy], board[yy - 1], BW);
        memset(board[0], 0, BW);
        y++;
    }

    if (cleared > 0) {
        flash_t = cleared == 4 ? 0.28f : 0.18f;
        c_shake(cleared == 4 ? 2.0f : 1.2f);
        c_sfx(SFX_SCORE);
        int base = (int[]){ 0, 100, 300, 500, 800 }[cleared] * level;
        if (cleared == 4) {
            if (b2b) base = base * 3 / 2;
            b2b = true;
        } else {
            b2b = false;
        }
        combo++;
        if (combo > 0) base += 50 * combo * level;
        score += base;
        lines += cleared;
        level = 1 + lines / 10;
    } else {
        combo = -1;
        c_sfx(SFX_LOCK);
    }

    ptype = next[0];
    for (int i = 0; i < 4; i++) next[i] = next[i + 1];
    next[4] = -1;
    fill_next();
    prot = 0;
    px = ptype == 3 ? 4 : 3;
    py = 0;
    hold_used = false;
    lock_t = 0;
    lock_resets = 0;
    fall_t = 0;
    if (!valid()) { over = true; c_sfx(SFX_GAME_OVER); }
}

static void spawn(void) {
    fill_next();
    ptype = next[0];
    for (int i = 0; i < 4; i++) next[i] = next[i + 1];
    next[4] = -1;
    fill_next();
    prot = 0;
    px = ptype == 3 ? 4 : 3;
    py = 0;
    hold_used = false;
    lock_t = 0;
    lock_resets = 0;
    fall_t = 0;
    if (!valid()) { over = true; c_sfx(SFX_GAME_OVER); }
}

static const BlockConfig *C;

void block_kit_init(const BlockConfig *cfg) {
    C = cfg;
    memset(board, 0, sizeof board);
    memset(shape, 0, sizeof shape);
    build_shapes();
    for (int i = 0; i < 5; i++) next[i] = -1;
    bag_i = 7;
    hold_type = -1;
    hold_used = false;
    score = 0; lines = 0; level = 1; combo = -1; b2b = false; over = false;
    fall_t = 0; lock_t = 0; lock_resets = 0; flash_t = 0;
    fill_next();
    spawn();
}

static void move(int dx, int dy) {
    if (valid_at(ptype, prot, px + dx, py + dy)) {
        px += dx; py += dy;
        c_sfx(SFX_MOVE);
        if (!valid_at(ptype, prot, px, py + 1) && lock_resets < 15) { lock_t = 0; lock_resets++; }
    }
}

static void rotate_piece(int dir) {
    if (ptype == 3) return; // O piece has no rotation
    int nr = (prot + (dir > 0 ? 1 : 3)) % 4;
    int idx;
    if (dir > 0) idx = prot == 0 ? 0 : prot == 1 ? 2 : prot == 2 ? 4 : 6;
    else idx = prot == 0 ? 7 : prot == 1 ? 1 : prot == 2 ? 3 : 5;
    const int (*table)[5][2] = ptype == 0 ? K_I : K_JLSTZ;
    for (int k = 0; k < 5; k++) {
        int nx = px + table[idx][k][0];
        int ny = py + table[idx][k][1];
        if (valid_at(ptype, nr, nx, ny)) {
            prot = nr; px = nx; py = ny;
            c_sfx(SFX_TICK);
            if (!valid_at(ptype, prot, px, py + 1) && lock_resets < 15) { lock_t = 0; lock_resets++; }
            return;
        }
    }
}

static void hold_piece(void) {
    if (hold_used) return;
    if (hold_type < 0) {
        hold_type = ptype;
        ptype = next[0];
        for (int i = 0; i < 4; i++) next[i] = next[i + 1];
        next[4] = -1;
        fill_next();
    } else {
        int t = hold_type; hold_type = ptype; ptype = t;
    }
    prot = 0;
    px = ptype == 3 ? 4 : 3;
    py = 0;
    hold_used = true;
    lock_t = 0;
    lock_resets = 0;
    fall_t = 0;
    c_sfx(SFX_TICK);
    if (!valid()) over = true;
}

void block_kit_update(Input in, float dt) {
    if (over) return;
    if (flash_t > 0) flash_t -= dt;

    if (in.left_pressed) move(-1, 0);
    if (in.right_pressed) move(1, 0);
    if (in.rotate_cw) rotate_piece(1);
    if (in.rotate_ccw) rotate_piece(-1);
    if (in.hold) hold_piece();

    if (in.action) {
        int dist = 0;
        while (valid_at(ptype, prot, px, py + 1)) { py++; dist++; }
        score += dist * 2;
        c_shake(0.55f);
        lock_piece();
        return;
    }

    float interval = C->base_fall - (level - 1) * C->fall_dec;
    if (interval < C->min_fall) interval = C->min_fall;
    float speed = in.down ? 10.0f : 1.0f;
    fall_t += dt * speed;
    if (fall_t >= interval) {
        fall_t -= interval;
        if (valid_at(ptype, prot, px, py + 1)) {
            py++;
            if (in.down) score++;
            lock_t = 0;
        }
    }

    if (!valid_at(ptype, prot, px, py + 1)) {
        lock_t += dt;
        if (lock_t >= C->lock_delay) lock_piece();
    } else {
        lock_t = 0;
    }
}

static Color pcolor(int t) {
    switch (t) {
    case 0: return P_MINT;
    case 1: return P_SKY;
    case 2: return P_PEACH;
    case 3: return P_BUTTER;
    case 4: return P_LAVENDER;
    case 5: return P_ROSE;
    default: return P_SAGE;
    }
}

static void draw_cell(int x, int y, Color c) {
    c_rect(OX + x * CELL + 1, OY + y * CELL + 1, CELL - 2, CELL - 2, c);
    c_rect(OX + x * CELL + 2, OY + y * CELL + 2, CELL - 4, 1,
           (Color){ 255, 248, 238, 90 });
    c_rect(OX + x * CELL + 2, OY + y * CELL + CELL - 4, CELL - 4, 1,
           (Color){ 61, 47, 66, 35 });
}

void block_kit_draw(void) {
    // Pastel workshop: lavender wall, cream cabinet, plum board.
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    for (int x = 0; x < SCREEN_W; x += 18) {
        c_rect(x, 0, 1, SCREEN_H, (Color){ 255, 248, 238, 22 });
    }

    // A little window and plant in the side margins.
    Rectangle win = { 9, 38, 44, 56 };
    c_rect(win.x + 2, win.y + 2, win.width, win.height, (Color){ 61, 47, 66, 35 });
    c_rect(win.x, win.y, win.width, win.height, P_SKY);
    c_rect(win.x + 4, win.y + 8, 12, 4, P_CREAM);
    c_rect(win.x + 8, win.y + 4, 8, 4, P_CREAM);
    c_rect(win.x + 22, win.y + 20, 10, 4, P_CREAM);
    c_rect_lines(win.x, win.y, win.width, win.height, 2, P_CREAM);
    c_rect(win.x + win.width * 0.5f - 1, win.y, 2, win.height, P_CREAM);
    c_rect(win.x, win.y + win.height * 0.5f - 1, win.width, 2, P_CREAM);

    c_rect(12, 214, 38, 26, P_PEACH);
    c_rect(16, 208, 30, 8, P_CREAM2);
    c_rect(18, 188, 5, 22, P_SAGE);
    c_rect(23, 182, 7, 16, P_MINT);
    c_rect(31, 186, 6, 24, P_SAGE);
    c_rect(38, 192, 5, 20, P_MINT);

    for (int i = 0; i < 3; i++) {
        c_rect(424 + i * 14, 226 - i * 5, 12, 12, i == 0 ? P_MINT : i == 1 ? P_BUTTER : P_PEACH);
        c_rect_lines(424 + i * 14, 226 - i * 5, 12, 12, 1, P_PLUM2);
    }

    // Board cabinet.
    Rectangle bf = { OX - 6, OY - 6, BW * CELL + 12, BH * CELL + 12 };
    c_rect(bf.x + 4, bf.y + 4, bf.width, bf.height, (Color){ 61, 47, 66, 45 });
    c_rect(bf.x, bf.y, bf.width, bf.height, P_CREAM);
    c_rect_lines(bf.x, bf.y, bf.width, bf.height, 3, P_PLUM);
    c_rect(OX, OY, BW * CELL, BH * CELL, P_PLUM);
    for (int y = 0; y <= BH; y++)
        c_line(OX, OY + y * CELL, OX + BW * CELL, OY + y * CELL,
               (Color){ 250, 240, 226, 34 });
    for (int x = 0; x <= BW; x++)
        c_line(OX + x * CELL, OY, OX + x * CELL, OY + BH * CELL,
               (Color){ 250, 240, 226, 34 });

    for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) {
        if (board[y][x]) draw_cell(x, y, pcolor(board[y][x] - 1));
    }
    if (flash_t > 0) {
        int a = (int)(flash_t * 420);
        if (a > 90) a = 90;
        c_rect(OX, OY, BW * CELL, BH * CELL, (Color){ 250, 240, 226, (unsigned char)a });
    }

    int gy = py;
    while (valid_at(ptype, prot, px, gy + 1)) gy++;
    int n = psize[ptype];
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        if (!shape[ptype][prot][y][x]) continue;
        c_rect_lines(OX + (px + x) * CELL + 1, OY + (gy + y) * CELL + 1,
                     CELL - 2, CELL - 2, 1, (Color){ 250, 240, 226, 95 });
    }
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        if (!shape[ptype][prot][y][x]) continue;
        if (py + y >= 0) draw_cell(px + x, py + y, pcolor(ptype));
    }

    // Sidebar.
    Rectangle side = { PANEL_X - 4, PANEL_Y - 4, PANEL_W + 8, PANEL_H + 8 };
    c_rect(side.x + 4, side.y + 4, side.width, side.height, (Color){ 61, 47, 66, 45 });
    c_rect(side.x, side.y, side.width, side.height, P_CREAM);
    c_rect_lines(side.x, side.y, side.width, side.height, 3, P_PLUM);
    c_text("NEXT", PANEL_X + 10, PANEL_Y + 8, 8, P_PLUM2);
    for (int i = 0; i < 5; i++) {
        int t = next[i];
        if (t < 0) continue;
        int tn = psize[t];
        int bx = PANEL_X + (PANEL_W - tn * 7) / 2;
        int by = PANEL_Y + 26 + i * 34;
        for (int y = 0; y < tn; y++) for (int x = 0; x < tn; x++) {
            if (shape[t][0][y][x]) c_rect(bx + x * 7, by + y * 7, 6, 6, pcolor(t));
        }
    }

    c_rect(PANEL_X + 10, PANEL_Y + 202, PANEL_W - 20, 2, P_PEACH);
    c_text("HOLD", PANEL_X + 10, PANEL_Y + 212, 8, P_PLUM2);
    if (hold_type >= 0) {
        int hn = psize[hold_type];
        int hx = PANEL_X + (PANEL_W - hn * 8) / 2;
        for (int y = 0; y < hn; y++) for (int x = 0; x < hn; x++) {
            if (shape[hold_type][0][y][x]) {
                c_rect(hx + x * 8, PANEL_Y + 230 + y * 8, 7, 7, pcolor(hold_type));
            }
        }
    }

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 88, 3, P_PLUM);
        c_text_center("GAME OVER", SCREEN_W * 0.5f, 100, 28, P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), SCREEN_W * 0.5f, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 158, 8, P_PLUM2);
    }
}

const char *block_kit_hud(void) {
    return TextFormat("SCORE %d   LINES %d   LEVEL %d   COMBO %d%s",
                      score, lines, level, combo > 0 ? combo : 0, b2b ? "   B2B" : "");
}
