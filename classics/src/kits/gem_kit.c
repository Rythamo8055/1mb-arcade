#include "gem_kit.h"
#include <string.h>
#include <stdlib.h>

#define N 8
#define CELL 28
#define OX ((SCREEN_W - N * CELL) / 2)
#define OY 32

static unsigned char board[N][N];
static int score, moves, curx, cury, selx, sely;
static bool selected, over;

static unsigned char rnd_gem(void) { return core_rnd() % 6; }

static bool find_matches(bool mark[N][N]) {
    bool any = false;
    memset(mark, 0, N * N);
    for (int y = 0; y < N; y++) for (int x = 0; x < N - 2; x++) {
        int v = board[y][x];
        if (!v) continue;
        int n = 1;
        while (x + n < N && board[y][x + n] == v) n++;
        if (n >= 3) { for (int k = 0; k < n; k++) mark[y][x + k] = true; any = true; }
        x += n - 1;
    }
    for (int x = 0; x < N; x++) for (int y = 0; y < N - 2; y++) {
        int v = board[y][x];
        if (!v) continue;
        int n = 1;
        while (y + n < N && board[y + n][x] == v) n++;
        if (n >= 3) { for (int k = 0; k < n; k++) mark[y + k][x] = true; any = true; }
        y += n - 1;
    }
    return any;
}

static void collapse(void) {
    for (int x = 0; x < N; x++) {
        int w = N - 1;
        for (int y = N - 1; y >= 0; y--) if (board[y][x]) {
            board[w][x] = board[y][x];
            w--;
        }
        while (w >= 0) board[w--][x] = rnd_gem();
    }
}

static void resolve(void) {
    bool mark[N][N];
    while (find_matches(mark)) {
        int n = 0;
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (mark[y][x]) {
            board[y][x] = 0; n++;
        }
        score += n * 10;
        collapse();
        c_sfx(SFX_COIN);
    }
}

static bool swap_if_match(int x1, int y1, int x2, int y2) {
    unsigned char t = board[y1][x1];
    board[y1][x1] = board[y2][x2];
    board[y2][x2] = t;
    bool mark[N][N];
    if (find_matches(mark)) return true;
    t = board[y1][x1]; board[y1][x1] = board[y2][x2]; board[y2][x2] = t;
    return false;
}

static void fill_board(void);
static bool has_move(void);

static void try_swap(int x2, int y2) {
    if (!selected) {
        selected = true; selx = curx; sely = cury; c_sfx(SFX_TICK);
        return;
    }
    int dx = curx - selx, dy = cury - sely;
    if (abs(dx) + abs(dy) == 1) {
        if (swap_if_match(selx, sely, curx, cury)) {
            moves--;
            resolve();
            c_sfx(SFX_SCORE);
            if (moves <= 0) over = true;
            else if (!has_move()) { fill_board(); c_sfx(SFX_LEVEL); }
            selected = false;
        } else {
            c_sfx(SFX_ERROR);
            selected = false;
        }
    } else if (dx == 0 && dy == 0) {
        selected = false;
    } else {
        selx = curx; sely = cury;
        c_sfx(SFX_TICK);
    }
}

static void fill_board(void) {
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        int v;
        do { v = rnd_gem(); } while ((x >= 2 && board[y][x - 1] == v + 1 && board[y][x - 2] == v + 1) ||
                                      (y >= 2 && board[y - 1][x] == v + 1 && board[y - 2][x] == v + 1));
        board[y][x] = (unsigned char)(v + 1);
    }
}

static bool has_move(void) {
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        if (x + 1 < N) {
            unsigned char t = board[y][x]; board[y][x] = board[y][x + 1]; board[y][x + 1] = t;
            bool mark[N][N];
            bool m = find_matches(mark);
            t = board[y][x]; board[y][x] = board[y][x + 1]; board[y][x + 1] = t;
            if (m) return true;
        }
        if (y + 1 < N) {
            unsigned char t = board[y][x]; board[y][x] = board[y + 1][x]; board[y + 1][x] = t;
            bool mark[N][N];
            bool m = find_matches(mark);
            t = board[y][x]; board[y][x] = board[y + 1][x]; board[y + 1][x] = t;
            if (m) return true;
        }
    }
    return false;
}

void gem_kit_init(void) {
    score = 0; moves = 30; curx = cury = 3; selected = false; over = false;
    fill_board();
}

void gem_kit_update(Input in, float dt) {
    (void)dt;
    if (over) { if (in.restart || in.confirm) gem_kit_init(); return; }
    int ox = curx, oy = cury;
    if (in.left_pressed) curx--;
    if (in.right_pressed) curx++;
    if (in.up_pressed) cury--;
    if (in.down_pressed) cury++;
    if (curx < 0) curx = 0;
    if (curx >= N) curx = N - 1;
    if (cury < 0) cury = 0;
    if (cury >= N) cury = N - 1;
    if (curx != ox || cury != oy) c_sfx(SFX_MOVE);

    if (in.mouse_gx >= OX && in.mouse_gx < OX + N * CELL &&
        in.mouse_gy >= OY && in.mouse_gy < OY + N * CELL) {
        int mx = (int)(in.mouse_gx - OX) / CELL, my = (int)(in.mouse_gy - OY) / CELL;
        if (in.mouse_left) { curx = mx; cury = my; try_swap(mx, my); }
    }

    if (in.action || in.confirm) try_swap(curx, cury);
}

static Color gem_color(int v) {
    switch (v) {
    case 1: return P_MINT;
    case 2: return P_PEACH;
    case 3: return P_BUTTER;
    case 4: return P_SKY;
    case 5: return P_LAVENDER;
    default: return P_ROSE;
    }
}

void gem_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_CREAM2);
    c_rect(OX - 7, OY - 7, N * CELL + 14, N * CELL + 14, P_CREAM);
    c_rect_lines(OX - 7, OY - 7, N * CELL + 14, N * CELL + 14, 3, P_PLUM);
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float cx = OX + x * CELL, cy = OY + y * CELL;
        c_rect(cx + 1, cy + 1, CELL - 2, CELL - 2, (Color){ 235, 219, 201, 255 });
        int v = board[y][x];
        if (!v) continue;
        Color c = gem_color(v);
        if (v & 1) {
            DrawTriangle((Vector2){ cx + CELL * 0.5f, cy + 3 }, (Vector2){ cx + CELL - 4, cy + CELL * 0.5f },
                         (Vector2){ cx + CELL * 0.5f, cy + CELL - 3 }, c);
            DrawTriangle((Vector2){ cx + CELL * 0.5f, cy + 3 }, (Vector2){ cx + 4, cy + CELL * 0.5f },
                         (Vector2){ cx + CELL * 0.5f, cy + CELL - 3 }, c);
        } else {
            c_circle(cx + CELL * 0.5f, cy + CELL * 0.5f, CELL * 0.32f, c);
        }
        c_rect(cx + 5, cy + 5, 3, 3, (Color){ 255, 248, 238, 150 });
    }
    c_rect_lines(OX + curx * CELL, OY + cury * CELL, CELL, CELL, 2, P_PLUM);
    if (selected) c_rect_lines(OX + selx * CELL - 2, OY + sely * CELL - 2, CELL + 4, CELL + 4, 2, P_ROSE);

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 88, 3, P_PLUM);
        c_text_center("OUT OF MOVES", SCREEN_W * 0.5f, 100, 28, P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), SCREEN_W * 0.5f, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 158, 8, P_PLUM2);
    }
}

const char *gem_kit_hud(void) {
    return TextFormat("SCORE %d   MOVES %d", score, moves);
}
