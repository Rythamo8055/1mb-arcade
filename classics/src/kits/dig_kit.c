#include "dig_kit.h"
#include <string.h>

#define GW 16
#define GH 9
#define CELL 30

static const char *levels[] = {
    "################" "#@...o....o...E#" "#..R........R..#" "#....o....o....#" "#..R.......R...#" "#....o...o.....#" "#..R........R..#" "#..............#" "################",
    "################" "#E............@#" "#..R...o...R...#" "#....R...R.....#" "#..o.......o...#" "#....R...R.....#" "#..R...o...R...#" "#..............#" "################",
    "################" "#@...o....o...E#" "#..R.......R...#" "#..R..o.o..R...#" "#..R.......R...#" "#..RR.....RR...#" "#.....o.o......#" "#..............#" "################",
    "################" "#@....R...R...E#" "#..o..R...R....#" "#.....R...R....#" "#..R..R...R....#" "#..R...........#" "#..R..o...o....#" "#..............#" "################",
    "################" "#@..o..o..o..E.#" "#..R..R..R.....#" "#..............#" "#..o..o..o.....#" "#..R..R..R.....#" "#..............#" "#..............#" "################",
};
#define NLEV ((int)(sizeof levels / sizeof levels[0]))

static unsigned char grid[GH][GW];
static int px, py, level, gems, total_gems, lives, score, face;
static bool won, over, all_clear;
static float msg_t;

static void load_level(int n) {
    level = n;
    memset(grid, 2, sizeof grid);
    gems = total_gems = 0;
    won = over = all_clear = false;
    msg_t = 0;
    face = 1;
    const char *m = levels[n];
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) {
        char c = m[y * GW + x];
        if (c == '#') grid[y][x] = 2;
        else if (c == 'R') grid[y][x] = 2;
        else if (c == 'o') { grid[y][x] = 3; gems++; total_gems++; }
        else if (c == 'E') grid[y][x] = 4;
        else if (c == '@') { grid[y][x] = 1; px = x; py = y; }
        else grid[y][x] = 0;
    }
}

void dig_kit_init(void) {
    lives = 3;
    score = 0;
    load_level(0);
}

static void die(void) {
    lives--;
    c_shake(5);
    c_sfx(SFX_HIT);
    if (lives <= 0) {
        over = true;
        c_sfx(SFX_GAME_OVER);
    } else load_level(level);
}

static bool fall_rocks(void) {
    for (int y = GH - 2; y >= 1; y--) {
        for (int x = 1; x < GW - 1; x++) {
            if (grid[y][x] != 2) continue;
            if (grid[y + 1][x] != 1) continue;
            if (px == x && py == y + 1) { die(); return true; }
            grid[y][x] = 1;
            grid[y + 1][x] = 2;
            c_sfx(SFX_LOCK);
        }
    }
    return false;
}

static void step(int dx, int dy) {
    int nx = px + dx, ny = py + dy;
    face = dx < 0 ? -1 : dx > 0 ? 1 : face;
    unsigned char t = grid[ny][nx];
    if (t == 2) { c_sfx(SFX_ERROR); return; }
    if (t == 4 && gems > 0) {
        msg_t = 1.2f;
        c_sfx(SFX_ERROR);
        return;
    }
    if (t == 3) {
        gems--;
        score += 100;
        c_sfx(SFX_COIN);
    } else {
        c_sfx(SFX_MOVE);
    }
    grid[ny][nx] = 1;
    px = nx; py = ny;
    if (fall_rocks()) return;
    if (t == 4 && gems == 0) {
        won = true;
        all_clear = level == NLEV - 1;
        score += 500;
        c_sfx(SFX_LEVEL);
    }
}

void dig_kit_update(Input in, float dt) {
    if (msg_t > 0) msg_t -= dt;
    if (over) {
        if (in.restart || in.confirm) {
            lives = 3;
            score = 0;
            load_level(0);
        }
        return;
    }
    if (won) {
        if (all_clear) {
            if (in.restart || in.confirm || in.action) {
                lives = 3;
                score = 0;
                load_level(0);
            }
        } else if (in.confirm || in.action) {
            load_level(level + 1);
        }
        return;
    }
    if (in.restart) { load_level(level); return; }

    if (in.left_pressed) step(-1, 0);
    else if (in.right_pressed) step(1, 0);
    else if (in.up_pressed) step(0, -1);
    else if (in.down_pressed) step(0, 1);
}

static void draw_player(void) {
    float x = px * CELL, y = py * CELL;
    c_circle(x + CELL * 0.5f, y + CELL * 0.68f, 9, (Color){ 61, 47, 66, 55 });
    c_rect(x + 6, y + 8, 18, 16, P_SAGE);
    c_rect(x + 7, y + 5, 16, 5, P_BUTTER);
    c_rect(x + 6, y + 9, 18, 2, P_MINT);
    c_rect(x + 10, y + 13, 2, 2, P_CREAM);
    c_rect(x + 18, y + 13, 2, 2, P_CREAM);
    c_rect(x + 14, y + 17, 2, 1, P_ROSE);
    c_rect(x + 8, y + 23, 4, 3, P_PLUM2);
    c_rect(x + 18, y + 23, 4, 3, P_PLUM2);
    c_rect(x + (face < 0 ? 4 : 24), y + 12, 2, 3, P_BUTTER);
}

void dig_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PEACH);
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) {
        float cx = x * CELL, cy = y * CELL;
        unsigned char t = grid[y][x];
        if (t == 1 || t == 4) {
            c_rect(cx, cy, CELL, CELL, P_CREAM2);
            c_rect(cx + 2, cy + 2, CELL - 4, CELL - 4, (Color){ 240, 227, 211, 255 });
            c_rect(cx, cy, CELL, 1, (Color){ 61, 47, 66, 24 });
            c_rect(cx, cy, 1, CELL, (Color){ 61, 47, 66, 24 });
        } else if (t == 2) {
            c_rect(cx, cy, CELL, CELL, P_PLUM2);
            c_rect(cx + 2, cy + 2, CELL - 4, CELL - 8, P_LAVENDER);
            c_rect(cx + 4, cy + 4, 8, 3, (Color){ 230, 218, 240, 255 });
            c_rect(cx + 4, cy + CELL - 6, CELL - 8, 4, P_PLUM);
            c_rect(cx + 16, cy + 10, 1, 7, P_PLUM2);
            c_rect(cx + 10, cy + 17, 8, 1, P_PLUM2);
        } else {
            c_rect(cx, cy, CELL, CELL, P_PEACH);
            c_rect(cx + 3, cy + 4, 2, 2, (Color){ 244, 177, 155, 255 });
            c_rect(cx + 19, cy + 10, 2, 2, (Color){ 244, 177, 155, 255 });
            c_rect(cx + 9, cy + 23, 2, 2, (Color){ 244, 177, 155, 255 });
            if (t == 3) {
                c_circle(cx + CELL * 0.5f, cy + CELL * 0.5f, 8, P_MINT);
                DrawPoly((Vector2){ cx + CELL * 0.5f, cy + CELL * 0.5f }, 4, 10, 45, P_MINT);
                c_circle(cx + CELL * 0.5f - 2, cy + CELL * 0.5f - 2, 3, P_CREAM);
            }
        }
        if (t == 4) {
            c_rect(cx + 5, cy + 4, CELL - 10, CELL - 4, P_PLUM);
            c_rect(cx + 8, cy + 7, CELL - 16, CELL - 10, P_MINT);
            c_circle(cx + CELL - 9, cy + CELL * 0.55f, 2, P_BUTTER);
            if (gems == 0) c_rect_lines(cx + 3, cy + 2, CELL - 6, CELL - 4, 2, P_CREAM);
        }
    }

    draw_player();

    if (msg_t > 0) {
        c_rect(50, 4, 380, 18, P_CREAM);
        c_rect_lines(50, 4, 380, 18, 2, P_PLUM);
        c_text_center("COLLECT EVERY GEM", SCREEN_W * 0.5f, 7, 8, P_ROSE);
    }

    if (won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 170 });
        c_rect(SCREEN_W * 0.5f - 130, 82, 260, 104, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 130, 82, 260, 104, 3, P_PLUM);
        c_text_center(all_clear ? "GARDEN CLEAR" : "TUNNEL CLEAR", SCREEN_W * 0.5f, 98, 24,
                      all_clear ? P_SAGE : P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), SCREEN_W * 0.5f, 136, 12, P_PLUM);
        c_text_center(all_clear ? "ENTER TO PLAY AGAIN" : "ENTER FOR NEXT GARDEN",
                      SCREEN_W * 0.5f, 156, 8, P_PLUM2);
    }
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 88, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 88, 240, 88, 3, P_PLUM);
        c_text_center("CRUSHED", SCREEN_W * 0.5f, 104, 24, P_ROSE);
        c_text_center("R TO DIG AGAIN", SCREEN_W * 0.5f, 144, 8, P_PLUM2);
    }
}

const char *dig_kit_hud(void) {
    return TextFormat("LV %d/%d   GEMS %d/%d   LIVES %d", level + 1, NLEV,
                      total_gems - gems, total_gems, lives);
}
