#include "nonogram_kit.h"
#include <string.h>

#define N 10
#define CELL 20
#define OX 160
#define OY 55

static unsigned char sol[N][N], state[N][N];
static int row_n[N], col_n[N], row_clue[N][6], col_clue[N][6];
static int filled, total;
static float hover_x = -1, hover_y = -1;
static bool over;

static void clues(void) {
    for (int y = 0; y < N; y++) {
        row_n[y] = 0;
        int run = 0;
        for (int x = 0; x <= N; x++) {
            if (x < N && sol[y][x]) run++;
            else if (run) { row_clue[y][row_n[y]++] = run; run = 0; }
        }
    }
    for (int x = 0; x < N; x++) {
        col_n[x] = 0;
        int run = 0;
        for (int y = 0; y <= N; y++) {
            if (y < N && sol[y][x]) run++;
            else if (run) { col_clue[x][col_n[x]++] = run; run = 0; }
        }
    }
}

void nonogram_kit_init(void) {
    for (int attempt = 0; attempt < 100; attempt++) {
        memset(sol, 0, sizeof sol);
        total = 0;
        for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) {
            int v = (core_rnd() % 100) < 42;
            sol[y][x] = sol[y][9 - x] = sol[9 - y][x] = sol[9 - y][9 - x] = (unsigned char)v;
        }
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) total += sol[y][x];
        if (total >= 18 && total <= 82) break;
    }
    memset(state, 0, sizeof state);
    clues();
    filled = 0;
    over = false;
    hover_x = hover_y = -1;
}

static bool check_win(void) {
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        if (sol[y][x] && state[y][x] != 1) return false;
        if (!sol[y][x] && state[y][x] == 1) return false;
    }
    return true;
}

void nonogram_kit_update(Input in, float dt) {
    (void)dt;
    if (over) {
        if (in.restart || in.confirm) nonogram_kit_init();
        return;
    }
    if (in.restart) { nonogram_kit_init(); return; }
    hover_x = in.mouse_gx; hover_y = in.mouse_gy;
    if (hover_x < OX || hover_x >= OX + N * CELL || hover_y < OY || hover_y >= OY + N * CELL) return;
    if (!in.mouse_left && !in.mouse_right) return;
    int x = (int)(hover_x - OX) / CELL;
    int y = (int)(hover_y - OY) / CELL;
    if (in.mouse_left) {
        state[y][x] = state[y][x] == 1 ? 0 : 1;
        c_sfx(state[y][x] ? SFX_MOVE : SFX_TICK);
    } else {
        state[y][x] = state[y][x] == 2 ? 0 : 2;
        c_sfx(SFX_TICK);
    }
    filled = 0;
    for (int yy = 0; yy < N; yy++) for (int xx = 0; xx < N; xx++) if (state[yy][xx] == 1) filled++;
    if (check_win()) { over = true; c_sfx(SFX_LEVEL); }
}

void nonogram_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(OX - 5, OY - 5, N * CELL + 10, N * CELL + 10, P_CREAM);
    c_rect_lines(OX - 5, OY - 5, N * CELL + 10, N * CELL + 10, 3, P_PLUM);

    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float cx = OX + x * CELL, cy = OY + y * CELL;
        c_rect(cx, cy, CELL, CELL, (x + y) & 1 ? P_CREAM2 : P_CREAM);
        if (state[y][x] == 1) {
            c_rect(cx + 2, cy + 2, CELL - 4, CELL - 4, P_PLUM);
            c_rect(cx + 4, cy + 4, 3, 3, P_PLUM2);
        } else if (state[y][x] == 2) {
            c_line(cx + 5, cy + 5, cx + CELL - 5, cy + CELL - 5, P_ROSE);
            c_line(cx + CELL - 5, cy + 5, cx + 5, cy + CELL - 5, P_ROSE);
        }
        c_rect_lines(cx, cy, CELL, CELL, 1, (Color){ 61, 47, 66, 40 });
    }
    for (int x = 0; x < N; x++) for (int k = 0; k < col_n[x]; k++) {
        int y = OY - 10 - (col_n[x] - 1 - k) * 10;
        c_text_center_scale(TextFormat("%d", col_clue[x][k]), OX + x * CELL + CELL * 0.5f, y,
                            1, P_PLUM);
    }
    for (int y = 0; y < N; y++) {
        int width = 0;
        for (int k = 0; k < row_n[y]; k++) width += c_text_width(TextFormat("%d", row_clue[y][k]), 1) + 3;
        int x = OX - 9 - width;
        for (int k = 0; k < row_n[y]; k++) {
            const char *num = TextFormat("%d", row_clue[y][k]);
            c_text_scale(num, x, OY + y * CELL + 6, 1, P_PLUM);
            x += c_text_width(num, 1) + 3;
        }
    }

    if (hover_x >= OX && hover_x < OX + N * CELL && hover_y >= OY && hover_y < OY + N * CELL) {
        int x = (int)(hover_x - OX) / CELL;
        int y = (int)(hover_y - OY) / CELL;
        c_rect_lines(OX + x * CELL, OY + y * CELL, CELL, CELL, 2, P_ROSE);
    }

    c_rect(376, 50, 92, 200, P_CREAM);
    c_rect_lines(376, 50, 92, 200, 2, P_PLUM);
    c_text_scale("PIXEL", 384, 60, 2, P_PLUM);
    c_text_scale("NONOGRAM", 384, 78, 1, P_PLUM2);
    c_text_scale(TextFormat("%d", filled), 384, 108, 3, P_ROSE);
    c_text_scale(TextFormat("/%d", total), 384, 138, 2, P_PLUM2);
    c_text_scale("L FILL", 384, 178, 1, P_PLUM2);
    c_text_scale("R MARK", 384, 194, 1, P_PLUM2);
    c_text_scale("R NEW", 384, 218, 1, P_PLUM2);

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 128, 88, 256, 92, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 128, 88, 256, 92, 3, P_PLUM);
        c_text_center("PIXEL CLEAR", SCREEN_W * 0.5f, 104, 24, P_SAGE);
        c_text_center("R FOR A NEW PUZZLE", SCREEN_W * 0.5f, 148, 8, P_PLUM2);
    }
}

const char *nonogram_kit_hud(void) {
    return TextFormat("FILLED %d/%d   %s", filled, total, over ? "SOLVED" : "10 x 10");
}
