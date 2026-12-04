#include "merge_kit.h"
#include <string.h>

static int g[4][4];
static int score;
static bool won, over, keep_playing;

static void spawn(void) {
    int empty[16], n = 0;
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++)
        if (!g[y][x]) empty[n++] = y * 4 + x;
    if (!n) return;
    int p = empty[core_rnd() % n];
    g[p / 4][p % 4] = (core_rnd() % 10 == 0) ? 4 : 2;
}

static bool can_move(void) {
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
        if (!g[y][x]) return true;
        if (x < 3 && g[y][x] == g[y][x + 1]) return true;
        if (y < 3 && g[y][x] == g[y + 1][x]) return true;
    }
    return false;
}

static bool slide(int dir) {
    int old[4][4];
    memcpy(old, g, sizeof g);
    for (int line = 0; line < 4; line++) {
        int v[4] = { 0 }, n = 0;
        for (int i = 0; i < 4; i++) {
            int x = dir == 1 ? 3 - i : i;
            int y = dir == 3 ? 3 - i : i;
            int val = (dir < 2) ? g[line][x] : g[y][line];
            if (val) v[n++] = val;
        }
        int out[4] = { 0 }, oi = 0;
        for (int i = 0; i < n; i++) {
            if (i + 1 < n && v[i] == v[i + 1]) {
                out[oi++] = v[i] * 2;
                score += v[i] * 2;
                if (v[i] * 2 == 2048) won = true;
                i++;
            } else out[oi++] = v[i];
        }
        for (int i = 0; i < 4; i++) {
            int x = dir == 1 ? 3 - i : i;
            int y = dir == 3 ? 3 - i : i;
            if (dir < 2) g[line][x] = out[i];
            else g[y][line] = out[i];
        }
    }
    return memcmp(old, g, sizeof g) != 0;
}

void merge_kit_init(void) {
    memset(g, 0, sizeof g);
    score = 0; won = over = keep_playing = false;
    spawn(); spawn();
}

void merge_kit_update(Input in, float dt) {
    (void)dt;
    if (over) {
        if (in.restart || in.confirm) merge_kit_init();
        return;
    }
    if (won && !keep_playing) {
        if (in.confirm || in.action) { keep_playing = true; won = false; }
        return;
    }
    int dir = -1;
    if (in.left_pressed) dir = 0;
    else if (in.right_pressed) dir = 1;
    else if (in.up_pressed) dir = 2;
    else if (in.down_pressed) dir = 3;
    if (dir >= 0 && slide(dir)) {
        spawn();
        c_sfx(SFX_MOVE);
        if (!can_move()) { over = true; c_sfx(SFX_GAME_OVER); }
    }
}

static Color tile_color(int v) {
    switch (v) {
    case 2: return P_CREAM;
    case 4: return P_BUTTER;
    case 8: return P_PEACH;
    case 16: return P_ROSE;
    case 32: return P_MINT;
    case 64: return P_SKY;
    case 128: return P_LAVENDER;
    case 256: return P_SAGE;
    default: return P_PLUM2;
    }
}

void merge_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    float cell = 50, gap = 5, ox = (SCREEN_W - (4 * cell + 3 * gap)) * 0.5f, oy = 34;
    c_rect(ox - 6, oy - 6, 4 * cell + 3 * gap + 12, 4 * cell + 3 * gap + 12, P_CREAM);
    c_rect_lines(ox - 6, oy - 6, 4 * cell + 3 * gap + 12, 4 * cell + 3 * gap + 12, 3, P_PLUM);
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
        float cx = ox + x * (cell + gap), cy = oy + y * (cell + gap);
        c_rect(cx, cy, cell, cell, (Color){ 235, 219, 201, 255 });
        int v = g[y][x];
        if (!v) continue;
        c_rect(cx + 2, cy + 2, cell - 4, cell - 4, tile_color(v));
        c_rect(cx + 4, cy + 4, cell - 8, 2, (Color){ 255, 248, 238, 110 });
        int sc = v >= 1000 ? 1 : v >= 100 ? 1 : 2;
        c_text_center_scale(TextFormat("%d", v), cx + cell * 0.5f,
                            cy + cell * 0.5f - 4 * sc, sc, P_PLUM);
    }
    if (won && !keep_playing) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 88, 3, P_PLUM);
        c_text_center("2048!", SCREEN_W * 0.5f, 100, 28, P_ROSE);
        c_text_center("ENTER TO CONTINUE", SCREEN_W * 0.5f, 144, 8, P_PLUM2);
    }
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 88, 3, P_PLUM);
        c_text_center("NO MOVES", SCREEN_W * 0.5f, 100, 28, P_ROSE);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 148, 8, P_PLUM2);
    }
}

const char *merge_kit_hud(void) {
    return TextFormat("SCORE %d   TARGET 2048", score);
}
