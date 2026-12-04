#include "sudoku_kit.h"
#include <string.h>

#define N 9
#define CELL 28
#define OX ((SCREEN_W - N * CELL) / 2)
#define OY 9

static unsigned char sol[N][N], val[N][N];
static bool given[N][N];
static int selr, selc, hints, filled;
static float elapsed;
static bool won;

static void shuffle(int *a, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = (int)(core_rnd() % (unsigned)(i + 1));
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

static void make_puzzle(void) {
    int base[N][N];
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++)
        base[r][c] = (r * 3 + r / 3 + c) % N;

    int dig[N], rows[N], cols[N], band[3] = { 0, 1, 2 };
    for (int i = 0; i < N; i++) dig[i] = i + 1;
    shuffle(dig, N);
    shuffle(band, 3);
    int k = 0;
    for (int b = 0; b < 3; b++) {
        int inner[3] = { 0, 1, 2 };
        shuffle(inner, 3);
        for (int j = 0; j < 3; j++) rows[k++] = band[b] * 3 + inner[j];
    }
    shuffle(band, 3);
    k = 0;
    for (int b = 0; b < 3; b++) {
        int inner[3] = { 0, 1, 2 };
        shuffle(inner, 3);
        for (int j = 0; j < 3; j++) cols[k++] = band[b] * 3 + inner[j];
    }

    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++)
        sol[r][c] = (unsigned char)dig[base[rows[r]][cols[c]]];

    int cells[81];
    for (int i = 0; i < 81; i++) cells[i] = i;
    shuffle(cells, 81);
    int removed = 48;
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) {
        val[r][c] = sol[r][c];
        given[r][c] = true;
    }
    for (int i = 0; i < removed; i++) {
        int r = cells[i] / N, c = cells[i] % N;
        val[r][c] = 0;
        given[r][c] = false;
    }
}

static int count_filled(void) {
    int n = 0;
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) if (val[r][c]) n++;
    return n;
}

static bool conflict(int r, int c) {
    int v = val[r][c];
    if (!v) return false;
    for (int i = 0; i < N; i++) {
        if (i != c && val[r][i] == v) return true;
        if (i != r && val[i][c] == v) return true;
    }
    int br = (r / 3) * 3, bc = (c / 3) * 3;
    for (int y = br; y < br + 3; y++) for (int x = bc; x < bc + 3; x++)
        if ((y != r || x != c) && val[y][x] == v) return true;
    return false;
}

static bool solved(void) {
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++)
        if (!val[r][c] || conflict(r, c)) return false;
    return true;
}

void sudoku_kit_init(void) {
    make_puzzle();
    selr = selc = 4;
    hints = 3;
    filled = count_filled();
    elapsed = 0;
    won = false;
}

static void check_win(void) {
    filled = count_filled();
    if (filled == 81 && solved()) {
        won = true;
        c_sfx(SFX_LEVEL);
    }
}

static void set_digit(int d) {
    if (won || given[selr][selc]) { if (!won) c_sfx(SFX_ERROR); return; }
    val[selr][selc] = (unsigned char)d;
    c_sfx(d ? SFX_MOVE : SFX_TICK);
    check_win();
}

void sudoku_kit_update(Input in, float dt) {
    if (won) {
        if (in.restart || in.confirm) sudoku_kit_init();
        return;
    }
    if (in.restart) { sudoku_kit_init(); return; }
    elapsed += dt;

    if (in.left_pressed) selc = (selc + N - 1) % N;
    if (in.right_pressed) selc = (selc + 1) % N;
    if (in.up_pressed) selr = (selr + N - 1) % N;
    if (in.down_pressed) selr = (selr + 1) % N;

    if (in.mouse_left && in.mouse_gx >= OX && in.mouse_gx < OX + N * CELL &&
        in.mouse_gy >= OY && in.mouse_gy < OY + N * CELL) {
        selc = (int)(in.mouse_gx - OX) / CELL;
        selr = (int)(in.mouse_gy - OY) / CELL;
        c_sfx(SFX_TICK);
    }

    int d = 0;
    if (in.one) d = 1;
    else if (in.two) d = 2;
    else if (in.three) d = 3;
    else if (in.four) d = 4;
    else if (in.five) d = 5;
    else if (in.six) d = 6;
    else if (in.seven) d = 7;
    else if (in.eight) d = 8;
    else if (in.nine) d = 9;
    if (d) set_digit(d);
    if (in.zero) set_digit(0);

    if (in.h_key) {
        if (hints <= 0) c_sfx(SFX_ERROR);
        else {
            int r = selr, c = selc;
            if (given[r][c] || (val[r][c] && !conflict(r, c))) {
                bool found = false;
                for (int y = 0; y < N && !found; y++) for (int x = 0; x < N; x++)
                    if (!given[y][x] && (!val[y][x] || conflict(y, x))) {
                        r = y; c = x; found = true; break;
                    }
            }
            if (!given[r][c] && val[r][c] != sol[r][c]) {
                val[r][c] = sol[r][c];
                hints--;
                c_sfx(SFX_COIN);
                check_win();
            }
        }
    }
}

void sudoku_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(OX - 5, OY - 5, N * CELL + 10, N * CELL + 10, P_CREAM);
    c_rect_lines(OX - 5, OY - 5, N * CELL + 10, N * CELL + 10, 3, P_PLUM);

    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) {
        float x = OX + c * CELL, y = OY + r * CELL;
        bool rel = r == selr || c == selc || (r / 3 == selr / 3 && c / 3 == selc / 3);
        Color bg = (r == selr && c == selc) ? P_PEACH : rel ? P_CREAM2 : P_CREAM;
        c_rect(x, y, CELL, CELL, bg);
        int v = val[r][c];
        if (v) {
            Color fg = given[r][c] ? P_PLUM : conflict(r, c) ? P_ROSE : P_SKY;
            c_text_center_scale(TextFormat("%d", v), x + CELL * 0.5f, y + 7, 2, fg);
        } else if (!given[r][c] && conflict(r, c)) {
            c_rect(x + 3, y + 3, CELL - 6, CELL - 6, (Color){ 255, 248, 238, 30 });
        }
        c_rect_lines(x, y, CELL, CELL, 1, (Color){ 61, 47, 66, 45 });
    }

    for (int i = 0; i <= N; i++) {
        float t = (i % 3 == 0) ? 2.0f : 1.0f;
        Color c = (i % 3 == 0) ? P_PLUM : (Color){ 61, 47, 66, 70 };
        c_rect(OX + i * CELL - t * 0.5f, OY, t, N * CELL, c);
        c_rect(OX, OY + i * CELL - t * 0.5f, N * CELL, t, c);
    }
    c_rect_lines(OX + selc * CELL, OY + selr * CELL, CELL, CELL, 3, P_ROSE);

    if (won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 130, 80, 260, 110, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 130, 80, 260, 110, 3, P_PLUM);
        c_text_center("SOLVED", SCREEN_W * 0.5f, 96, 24, P_SAGE);
        c_text_center(TextFormat("TIME %d:%02d   HINTS %d", (int)elapsed / 60, (int)elapsed % 60, 3 - hints),
                      SCREEN_W * 0.5f, 136, 12, P_PLUM);
        c_text_center("R FOR A NEW GRID", SCREEN_W * 0.5f, 156, 8, P_PLUM2);
    }
}

const char *sudoku_kit_hud(void) {
    int sec = (int)elapsed;
    return TextFormat("TIME %d:%02d   HINTS %d   FILLED %d/81",
                      sec / 60, sec % 60, hints, filled);
}
