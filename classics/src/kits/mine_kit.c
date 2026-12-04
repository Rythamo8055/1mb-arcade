#include "mine_kit.h"
#include <string.h>

#define MAXW 16
#define MAXH 16

static int mw = 9, mh = 9, mines = 10, cell = 24, ox, oy;
static unsigned char mine[MAXW][MAXH], open_[MAXW][MAXH], mark[MAXW][MAXH];
static int flags, opened, timer;
static bool started, over, won;

void mine_kit_setup(int w, int h, int m) {
    if (w > MAXW) w = MAXW;
    if (h > MAXH) h = MAXH;
    mw = w; mh = h; mines = m;
    cell = 24;
    if (240 / mw < cell) cell = 240 / mw;
    if (240 / mh < cell) cell = 240 / mh;
    if (cell < 8) cell = 8;
    ox = (SCREEN_W - mw * cell) / 2;
    oy = (SCREEN_H - mh * cell) / 2;
}

static int count(int x, int y) {
    int n = 0;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        int nx = x + dx, ny = y + dy;
        if (nx >= 0 && nx < mw && ny >= 0 && ny < mh && mine[nx][ny]) n++;
    }
    return n;
}

static void place(int sx, int sy) {
    int placed = 0;
    while (placed < mines) {
        int x = core_rnd() % mw, y = core_rnd() % mh;
        if (mine[x][y]) continue;
        if (x >= sx - 1 && x <= sx + 1 && y >= sy - 1 && y <= sy + 1) continue;
        mine[x][y] = 1; placed++;
    }
}

static void reveal(int x, int y) {
    if (x < 0 || x >= mw || y < 0 || y >= mh || open_[x][y] || mark[x][y] == 1) return;
    if (!started) { place(x, y); started = true; }
    open_[x][y] = 1; opened++;
    if (mine[x][y]) { over = true; c_sfx(SFX_GAME_OVER); return; }
    if (count(x, y) == 0) {
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++)
            if (dx || dy) reveal(x + dx, y + dy);
    }
}

static void chord(int x, int y) {
    if (!open_[x][y] || !count(x, y)) return;
    int f = 0;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        int nx = x + dx, ny = y + dy;
        if (nx >= 0 && nx < mw && ny >= 0 && ny < mh && mark[nx][ny] == 1) f++;
    }
    if (f != count(x, y)) return;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++)
        if (dx || dy) reveal(x + dx, y + dy);
}

void mine_kit_init(void) {
    memset(mine, 0, sizeof mine); memset(open_, 0, sizeof open_); memset(mark, 0, sizeof mark);
    flags = opened = timer = 0;
    started = over = won = false;
}

void mine_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm) mine_kit_init();
        return;
    }
    if (started) timer += (int)(dt * 60);
    if (in.mouse_gx < ox || in.mouse_gx >= ox + mw * cell ||
        in.mouse_gy < oy || in.mouse_gy >= oy + mh * cell) return;
    int x = (int)(in.mouse_gx - ox) / cell;
    int y = (int)(in.mouse_gy - oy) / cell;

    if (in.mouse_right) {
        if (!open_[x][y]) {
            mark[x][y] = (mark[x][y] + 1) % 3;
            flags = 0;
            for (int i = 0; i < mw; i++) for (int j = 0; j < mh; j++) if (mark[i][j] == 1) flags++;
            c_sfx(SFX_TICK);
        }
        return;
    }
    if (in.mouse_left) {
        if (mark[x][y] == 1) return;
        if (!started) { place(x, y); started = true; }
        if (open_[x][y]) { chord(x, y); return; }
        reveal(x, y);
        opened = 0;
        for (int i = 0; i < mw; i++) for (int j = 0; j < mh; j++) if (open_[i][j]) opened++;
        if (opened == mw * mh - mines) {
            won = true;
            c_sfx(SFX_LEVEL);
        }
    }
}

void mine_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(ox - 6, oy - 6, mw * cell + 12, mh * cell + 12, P_CREAM);
    c_rect_lines(ox - 6, oy - 6, mw * cell + 12, mh * cell + 12, 3, P_PLUM);
    int ts = cell >= 20 ? 12 : 8;

    for (int y = 0; y < mh; y++) for (int x = 0; x < mw; x++) {
        float cx = ox + x * cell, cy = oy + y * cell;
        if (!open_[x][y]) {
            c_rect(cx + 1, cy + 1, cell - 2, cell - 2, ((x + y) & 1) ? P_MINT : P_SKY);
            c_rect(cx + 2, cy + 2, cell - 4, 2, (Color){ 255, 248, 238, 100 });
            if (mark[x][y] == 1) c_text_center("F", cx + cell * 0.5f, cy + (cell - ts) * 0.5f, ts, P_ROSE);
            if (mark[x][y] == 2) c_text_center("?", cx + cell * 0.5f, cy + (cell - ts) * 0.5f, ts, P_PLUM2);
        } else {
            c_rect(cx + 1, cy + 1, cell - 2, cell - 2, P_CREAM2);
            if (mine[x][y] && (over || open_[x][y])) {
                c_circle(cx + cell * 0.5f, cy + cell * 0.5f, cell * 0.25f, P_PLUM);
                c_rect(cx + cell * 0.25f, cy + cell * 0.25f, 2, 2, P_CREAM);
            } else {
                int n = count(x, y);
                if (n) {
                    Color nc[9] = { P_CREAM, P_PLUM, P_SAGE, P_ROSE, P_LAVENDER, P_PEACH, P_SKY, P_BUTTER, P_PLUM2 };
                    c_text_center(TextFormat("%d", n), cx + cell * 0.5f, cy + (cell - ts) * 0.5f, ts, nc[n]);
                }
            }
        }
        c_rect_lines(cx, cy, cell, cell, 1, (Color){ 61, 47, 66, 55 });
    }

    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 130, 84, 260, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 130, 84, 260, 88, 3, P_PLUM);
        c_text_center(won ? "FIELD CLEAR" : "BOOM", SCREEN_W * 0.5f, 100, 28, won ? P_PLUM : P_ROSE);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 148, 8, P_PLUM2);
    }
}

const char *mine_kit_hud(void) {
    return TextFormat("%dx%d   MINES %d   FLAGS %d   TIME %d", mw, mh,
                      mines - flags, flags, timer / 60);
}
