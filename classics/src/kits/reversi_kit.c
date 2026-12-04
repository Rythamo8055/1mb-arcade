#include "reversi_kit.h"
#include <string.h>

#define B 8
#define CELL 30
#define OX 120
#define OY 15

static unsigned char bd[B][B];
static int turn, cpu_t;
static int cx[2] = { 2, 5 }, cy[2] = { 2, 5 };
static float pass_t;
static bool over, won;

static bool flips(int x, int y, int who, bool apply) {
    if (x < 0 || x >= B || y < 0 || y >= B || bd[y][x]) return false;
    bool any = false;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        if (!dx && !dy) continue;
        int nx = x + dx, ny = y + dy, n = 0;
        while (nx >= 0 && nx < B && ny >= 0 && ny < B && bd[ny][nx] == 3 - who) {
            nx += dx; ny += dy; n++;
        }
        if (n && nx >= 0 && nx < B && ny >= 0 && ny < B && bd[ny][nx] == who) {
            any = true;
            if (apply) {
                nx = x + dx; ny = y + dy;
                for (int k = 0; k < n; k++) { bd[ny][nx] = (unsigned char)who; nx += dx; ny += dy; }
            }
        }
    }
    return any;
}

static bool has_move(int who) {
    for (int y = 0; y < B; y++) for (int x = 0; x < B; x++)
        if (flips(x, y, who, false)) return true;
    return false;
}

static void counts(int *p, int *c) {
    *p = *c = 0;
    for (int y = 0; y < B; y++) for (int x = 0; x < B; x++) {
        if (bd[y][x] == 1) (*p)++;
        if (bd[y][x] == 2) (*c)++;
    }
}

static void finish_move(void) {
    for (;;) {
        turn = 3 - turn;
        if (has_move(turn)) {
            if (turn == 2 && !core_two_player()) cpu_t = 0.55f;
            return;
        }
        pass_t = 1.1f;
        if (!has_move(3 - turn)) {
            over = true;
            int p, c;
            counts(&p, &c);
            won = p >= c;
            c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
            return;
        }
    }
}

void reversi_kit_init(void) {
    memset(bd, 0, sizeof bd);
    bd[3][3] = bd[4][4] = 2;
    bd[3][4] = bd[4][3] = 1;
    turn = 1;
    cpu_t = pass_t = 0;
    over = won = false;
    cx[0] = 2; cy[0] = 2; cx[1] = 5; cy[1] = 5;
}

void reversi_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) reversi_kit_init();
        return;
    }
    if (in.restart) { reversi_kit_init(); return; }
    if (pass_t > 0) pass_t -= dt;

    if (core_two_player()) {
        Input pi = turn == 1 ? in : core_p2_input();
        int side = turn - 1;
        if (pi.left_pressed) cx[side] = (cx[side] + B - 1) % B;
        if (pi.right_pressed) cx[side] = (cx[side] + 1) % B;
        if (pi.up_pressed) cy[side] = (cy[side] + B - 1) % B;
        if (pi.down_pressed) cy[side] = (cy[side] + 1) % B;
        if (pi.action || pi.confirm) {
            int x = cx[side], y = cy[side];
            if (flips(x, y, turn, true)) {
                bd[y][x] = (unsigned char)turn;
                c_sfx(SFX_SCORE);
                finish_move();
            } else c_sfx(SFX_ERROR);
        }
        return;
    }

    if (turn == 2) {
        cpu_t -= dt;
        if (cpu_t > 0) return;
        int bx = -1, by = -1, best = -1000;
        for (int y = 0; y < B; y++) for (int x = 0; x < B; x++) if (flips(x, y, 2, false)) {
            int sc = 0;
            for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
                if (!dx && !dy) continue;
                int nx = x + dx, ny = y + dy, n = 0;
                while (nx >= 0 && nx < B && ny >= 0 && ny < B && bd[ny][nx] == 1) {
                    nx += dx; ny += dy; n++;
                }
                if (n && nx >= 0 && nx < B && ny >= 0 && ny < B && bd[ny][nx] == 2) sc += n;
            }
            if ((x == 0 || x == 7) && (y == 0 || y == 7)) sc += 12;
            else if (x == 0 || x == 7 || y == 0 || y == 7) sc += 2;
            if (sc > best) { best = sc; bx = x; by = y; }
        }
        if (bx >= 0) {
            flips(bx, by, 2, true);
            bd[by][bx] = 2;
            c_sfx(SFX_MOVE);
            finish_move();
        } else finish_move();
        return;
    }

    if (in.mouse_left && in.mouse_gx >= OX && in.mouse_gx < OX + B * CELL &&
        in.mouse_gy >= OY && in.mouse_gy < OY + B * CELL) {
        int x = (int)(in.mouse_gx - OX) / CELL;
        int y = (int)(in.mouse_gy - OY) / CELL;
        if (flips(x, y, 1, true)) {
            bd[y][x] = 1;
            c_sfx(SFX_SCORE);
            finish_move();
        } else c_sfx(SFX_ERROR);
    }
}

static void disc(float cx, float cy, int who) {
    c_circle(cx, cy + 2, 12, (Color){ 61, 47, 66, 55 });
    c_circle(cx, cy, 12, who == 1 ? P_PLUM : P_CREAM);
    c_circle(cx - 1, cy - 1, 8, who == 1 ? P_PLUM2 : P_PEACH);
    c_circle(cx - 3, cy - 4, 2, (Color){ 255, 248, 238, 140 });
}

void reversi_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_SAGE);
    c_rect(OX - 5, OY - 5, B * CELL + 10, B * CELL + 10, P_CREAM);
    c_rect_lines(OX - 5, OY - 5, B * CELL + 10, B * CELL + 10, 3, P_PLUM);
    for (int y = 0; y < B; y++) for (int x = 0; x < B; x++) {
        float cx = OX + x * CELL, cy = OY + y * CELL;
        c_rect(cx, cy, CELL, CELL, P_MINT);
        c_rect_lines(cx, cy, CELL, CELL, 1, (Color){ 61, 47, 66, 45 });
        if (bd[y][x]) disc(cx + CELL * 0.5f, cy + CELL * 0.5f, bd[y][x]);
        else if (!over && flips(x, y, core_two_player() ? turn : 1, false))
            c_circle(cx + CELL * 0.5f, cy + CELL * 0.5f, 4, (Color){ 61, 47, 66, 90 });
    }

    if (core_two_player()) {
        int p = turn - 1;
        c_rect_lines(OX + cx[p] * CELL + 1, OY + cy[p] * CELL + 1, CELL - 2, CELL - 2, 2,
                     p == 0 ? P_ROSE : P_MINT);
    }
    int p, c;
    counts(&p, &c);
    bool two = core_two_player();
    c_text_scale(two ? "P1" : "YOU", 24, 70, 2, P_PLUM);
    c_text_center(TextFormat("%d", p), 58, 94, 28, P_PLUM);
    c_text_scale(two ? "P2" : "CPU", 396, 70, 2, P_PLUM);
    c_text_center(TextFormat("%d", c), 424, 94, 28, P_CREAM);
    c_text_center(two ? (turn == 1 ? "P1 TURN" : "P2 TURN") : (turn == 1 ? "YOUR TURN" : "CPU"), 58, 145, 8, P_PLUM2);
    if (pass_t > 0) c_text_center("PASS", 424, 145, 8, P_ROSE);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 124, 88, 248, 92, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 124, 88, 248, 92, 3, P_PLUM);
        c_text_center(two ? (won ? "P1 WINS" : "P2 WINS") : (won ? "FIELD WON" : "FIELD LOST"),
                      SCREEN_W * 0.5f, 104, 24, won ? P_SAGE : P_ROSE);
        c_text_center(TextFormat("%d - %d", p, c), SCREEN_W * 0.5f, 142, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 156, 8, P_PLUM2);
    }
}

const char *reversi_kit_hud(void) {
    int p, c;
    counts(&p, &c);
    if (core_two_player()) return TextFormat("P1 %d   P2 %d   %s", p, c,
                                             over ? (won ? "P1 WINS" : "P2 WINS") :
                                             turn == 1 ? "P1 TURN" : "P2 TURN");
    return TextFormat("YOU %d   CPU %d   %s", p, c,
                      over ? (won ? "WIN" : "LOSS") : turn == 1 ? "YOUR TURN" : "CPU");
}
