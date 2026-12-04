#include "lights_kit.h"
#include <string.h>

#define N 5
#define CELL 38
#define OX ((SCREEN_W - N * CELL) / 2)
#define OY 44

static bool lit[N][N];
static int curx, cury, moves;
static bool won;

static void toggle(int x, int y) {
    if (x < 0 || x >= N || y < 0 || y >= N) return;
    lit[y][x] = !lit[y][x];
}

void lights_kit_init(void) {
    memset(lit, 0, sizeof lit);
    curx = cury = 2; moves = 0; won = false;
    for (int i = 0; i < 14; i++) {
        int x = core_rnd() % N, y = core_rnd() % N;
        toggle(x, y); toggle(x - 1, y); toggle(x + 1, y); toggle(x, y - 1); toggle(x, y + 1);
    }
    bool any = false;
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (lit[y][x]) any = true;
    if (!any) toggle(2, 2);
}

void lights_kit_update(Input in, float dt) {
    (void)dt;
    if (won) { if (in.restart || in.confirm) lights_kit_init(); return; }
    if (in.left_pressed) curx = (curx + N - 1) % N;
    if (in.right_pressed) curx = (curx + 1) % N;
    if (in.up_pressed) cury = (cury + N - 1) % N;
    if (in.down_pressed) cury = (cury + 1) % N;
    if (in.mouse_gx >= OX && in.mouse_gx < OX + N * CELL &&
        in.mouse_gy >= OY && in.mouse_gy < OY + N * CELL) {
        int mx = (int)(in.mouse_gx - OX) / CELL, my = (int)(in.mouse_gy - OY) / CELL;
        if (in.mouse_left) { curx = mx; cury = my; toggle(mx, my); moves++; c_sfx(SFX_TICK); }
    }
    if (in.action || in.confirm) {
        toggle(curx, cury); toggle(curx - 1, cury); toggle(curx + 1, cury);
        toggle(curx, cury - 1); toggle(curx, cury + 1);
        moves++; c_sfx(SFX_TICK);
    }
    bool alloff = true;
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (lit[y][x]) alloff = false;
    if (alloff) { won = true; c_sfx(SFX_LEVEL); }
}

void lights_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(OX - 8, OY - 8, N * CELL + 16, N * CELL + 16, P_CREAM);
    c_rect_lines(OX - 8, OY - 8, N * CELL + 16, N * CELL + 16, 3, P_PLUM);
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float cx = OX + x * CELL, cy = OY + y * CELL;
        c_rect(cx + 3, cy + 3, CELL - 6, CELL - 6, lit[y][x] ? P_BUTTER : P_PLUM2);
        if (lit[y][x]) c_circle(cx + CELL * 0.5f, cy + CELL * 0.5f, 10, P_CREAM);
    }
    c_rect_lines(OX + curx * CELL, OY + cury * CELL, CELL, CELL, 3, P_PLUM);

    if (won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 88, 3, P_PLUM);
        c_text_center("ALL DARK", SCREEN_W * 0.5f, 100, 28, P_PLUM);
        c_text_center(TextFormat("MOVES %d", moves), SCREEN_W * 0.5f, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 158, 8, P_PLUM2);
    }
}

const char *lights_kit_hud(void) {
    return TextFormat("MOVES %d", moves);
}
