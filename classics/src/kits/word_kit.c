#include "word_kit.h"
#include <string.h>

#define W 10
#define H 10
#define CELL 24
#define OX 20
#define OY 20

static const char *words[6] = { "PASTEL", "ARCADE", "GARDEN", "ROCKET", "MEADOW", "LANTERN" };
static char grid[W][H];
static bool mark[W][H], found[6];
static int sx, sy, got;
static bool over;

static bool place(const char *w) {
    int len = (int)strlen(w);
    for (int tries = 0; tries < 300; tries++) {
        int x = core_rnd() % W, y = core_rnd() % H;
        int dir = core_rnd() % 8;
        int dx = dir == 0 || dir == 4 || dir == 5 ? 1 : dir == 3 || dir == 6 || dir == 7 ? -1 : 0;
        int dy = dir == 1 || dir == 4 || dir == 6 ? 1 : dir == 2 || dir == 5 || dir == 7 ? -1 : 0;
        if (x + dx * (len - 1) < 0 || x + dx * (len - 1) >= W ||
            y + dy * (len - 1) < 0 || y + dy * (len - 1) >= H) continue;
        bool ok = true;
        for (int i = 0; i < len; i++) {
            char c = grid[x + dx * i][y + dy * i];
            if (c && c != w[i]) { ok = false; break; }
        }
        if (!ok) continue;
        for (int i = 0; i < len; i++) grid[x + dx * i][y + dy * i] = w[i];
        return true;
    }
    return false;
}

void word_kit_init(void) {
    bool all = false;
    for (int attempt = 0; attempt < 30 && !all; attempt++) {
        memset(grid, 0, sizeof grid);
        all = true;
        for (int i = 0; i < 6; i++) if (!place(words[i])) { all = false; break; }
    }
    if (!all) {
        memset(grid, 0, sizeof grid);
        for (int i = 0; i < 6; i++)
            for (int k = 0; words[i][k]; k++) grid[k][i] = words[i][k];
    }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
        if (!grid[x][y]) grid[x][y] = (char)('A' + core_rnd() % 26);
    memset(mark, 0, sizeof mark);
    memset(found, 0, sizeof found);
    got = 0;
    sx = sy = -1;
    over = false;
}

static bool line_word(int x1, int y1, int x2, int y2, int *wi) {
    int dx = x2 - x1, dy = y2 - y1;
    int dist = (dx > 0 ? dx : -dx);
    if (!dist) dist = (dy > 0 ? dy : -dy);
    if (!dist) return false;
    int len = dist + 1;
    int stepx = dx ? (dx > 0 ? 1 : -1) : 0;
    int stepy = dy ? (dy > 0 ? 1 : -1) : 0;
    if (dx && dy && (dx > 0 ? dx : -dx) != (dy > 0 ? dy : -dy)) return false;
    char buf[12];
    if (len >= (int)sizeof(buf)) return false;
    for (int i = 0; i < len; i++) buf[i] = grid[x1 + stepx * i][y1 + stepy * i];
    buf[len] = 0;
    for (int i = 0; i < 6; i++) if (!found[i]) {
        int wl = (int)strlen(words[i]);
        if (wl != len) continue;
        bool fwd = !strcmp(buf, words[i]);
        bool rev = true;
        for (int k = 0; k < wl; k++) if (buf[k] != words[i][wl - 1 - k]) { rev = false; break; }
        if (fwd || rev) { *wi = i; return true; }
    }
    return false;
}

void word_kit_update(Input in, float dt) {
    (void)dt;
    if (over) {
        if (in.restart || in.confirm) word_kit_init();
        return;
    }
    if (in.restart) { word_kit_init(); return; }
    if (!in.mouse_left || in.mouse_gx < OX || in.mouse_gx >= OX + W * CELL ||
        in.mouse_gy < OY || in.mouse_gy >= OY + H * CELL) return;
    int x = (int)(in.mouse_gx - OX) / CELL;
    int y = (int)(in.mouse_gy - OY) / CELL;
    if (sx < 0) { sx = x; sy = y; c_sfx(SFX_TICK); return; }
    if (sx == x && sy == y) { sx = sy = -1; return; }
    int wi = -1;
    if (line_word(sx, sy, x, y, &wi)) {
        int dx = x - sx, dy = y - sy;
        int len = (dx ? (dx > 0 ? dx : -dx) : (dy > 0 ? dy : -dy)) + 1;
        int stepx = dx ? (dx > 0 ? 1 : -1) : 0;
        int stepy = dy ? (dy > 0 ? 1 : -1) : 0;
        for (int i = 0; i < len; i++) mark[sx + stepx * i][sy + stepy * i] = true;
        found[wi] = true;
        got++;
        c_sfx(SFX_COIN);
        sx = sy = -1;
        if (got == 6) { over = true; c_sfx(SFX_LEVEL); }
    } else {
        c_sfx(SFX_ERROR);
        sx = sy = -1;
    }
}

void word_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(OX - 5, OY - 5, W * CELL + 10, H * CELL + 10, P_CREAM);
    c_rect_lines(OX - 5, OY - 5, W * CELL + 10, H * CELL + 10, 3, P_PLUM);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float cx = OX + x * CELL, cy = OY + y * CELL;
        c_rect(cx, cy, CELL, CELL, mark[x][y] ? P_BUTTER : ((x + y) & 1 ? P_CREAM2 : P_CREAM));
        if (sx == x && sy == y) c_rect(cx, cy, CELL, CELL, P_PEACH);
        c_text_center_scale(TextFormat("%c", grid[x][y]), cx + CELL * 0.5f, cy + 4, 2, P_PLUM);
        c_rect_lines(cx, cy, CELL, CELL, 1, (Color){ 61, 47, 66, 30 });
    }
    c_text_scale("FIND", 282, 20, 2, P_PLUM);
    for (int i = 0; i < 6; i++) {
        c_text_scale(words[i], 282, 46 + i * 20, 2, found[i] ? P_SAGE : P_PLUM2);
        if (found[i]) c_rect(282, 55 + i * 20, c_text_width(words[i], 2), 2, P_SAGE);
    }
    c_text_scale(TextFormat("%d / 6", got), 282, 178, 2, P_ROSE);

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 128, 88, 256, 92, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 128, 88, 256, 92, 3, P_PLUM);
        c_text_center("ALL WORDS FOUND", SCREEN_W * 0.5f, 104, 24, P_SAGE);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 148, 8, P_PLUM2);
    }
}

const char *word_kit_hud(void) {
    return TextFormat("WORDS %d/6   %s", got, over ? "CLEAR" : "HUNT");
}
