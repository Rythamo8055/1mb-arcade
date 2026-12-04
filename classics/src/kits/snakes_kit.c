#include "snakes_kit.h"

#define CELL 24
#define OX 10
#define OY 15
#define LADDERS 6
#define SNAKES 6

static int pos[2], turn, die;
static float cpu_t;
static float msg_t;
static bool over, won;

static const int lad[LADDERS][2] = { {3,22},{8,26},{20,41},{28,77},{50,91},{71,92} };
static const int snk[SNAKES][2] = { {17,7},{54,34},{62,19},{87,24},{93,73},{99,78} };

static void cell_xy(int n, float *x, float *y) {
    n--;
    int row = n / 10, col = n % 10;
    if (row & 1) col = 9 - col;
    *x = OX + col * CELL + CELL * 0.5f;
    *y = OY + (9 - row) * CELL + CELL * 0.5f;
}

void snakes_kit_init(void) {
    pos[0] = pos[1] = 0; turn = 0; die = 0; cpu_t = 0; msg_t = 0; over = won = false;
}

static void roll(void) {
    die = 1 + (int)(core_rnd() % 6);
    int p = turn;
    if (pos[p] + die <= 100) {
        pos[p] += die;
        for (int i = 0; i < LADDERS; i++) if (pos[p] == lad[i][0]) { pos[p] = lad[i][1]; msg_t = 1.2f; }
        for (int i = 0; i < SNAKES; i++) if (pos[p] == snk[i][0]) { pos[p] = snk[i][1]; msg_t = 1.2f; }
        if (pos[p] >= 100) { over = true; won = p == 0; c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER); return; }
    }
    c_sfx(SFX_LOCK);
    if (die == 6) cpu_t = 0.55f;
    else { turn ^= 1; cpu_t = 0.55f; msg_t = 0.8f; }
}

void snakes_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm || in.action) snakes_kit_init();
        return;
    }
    if (in.restart) { snakes_kit_init(); return; }
    if (msg_t > 0) msg_t -= dt;
    if ((turn == 0 || core_two_player()) && (in.action || in.confirm)) roll();
    if (turn == 1 && !core_two_player()) {
        cpu_t -= dt;
        if (cpu_t <= 0) roll();
    }
}

void snakes_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(OX - 8, OY - 8, 10 * CELL + 16, 10 * CELL + 16, P_CREAM);
    c_rect_lines(OX - 8, OY - 8, 10 * CELL + 16, 10 * CELL + 16, 3, P_PLUM);
    for (int n = 1; n <= 100; n++) {
        int row = (n - 1) / 10, col = (n - 1) % 10;
        if (row & 1) col = 9 - col;
        float x = OX + col * CELL, y = OY + (9 - row) * CELL;
        c_rect(x, y, CELL, CELL, (n & 1) ? P_CREAM2 : P_MINT);
        c_rect_lines(x, y, CELL, CELL, 1, (Color){ 61, 47, 66, 25 });
        c_text_center_scale(TextFormat("%d", n), x + CELL * 0.5f, y + 7, 1, P_PLUM2);
    }
    for (int i = 0; i < LADDERS; i++) {
        float x1, y1, x2, y2;
        cell_xy(lad[i][0], &x1, &y1); cell_xy(lad[i][1], &x2, &y2);
        c_line(x1 - 4, y1, x2 - 4, y2, P_PEACH);
        c_line(x1 + 4, y1, x2 + 4, y2, P_PEACH);
        for (int k = 1; k < 6; k++) {
            float t = k / 6.0f;
            c_line(x1 - 4 + (x2 - x1) * t, y1 + (y2 - y1) * t,
                   x1 + 4 + (x2 - x1) * t, y1 + (y2 - y1) * t, P_CREAM);
        }
    }
    for (int i = 0; i < SNAKES; i++) {
        float x1, y1, x2, y2;
        cell_xy(snk[i][0], &x1, &y1); cell_xy(snk[i][1], &x2, &y2);
        for (int k = 0; k < 8; k++) {
            float t = k / 8.0f, u = (k + 1) / 8.0f;
            float xa = x1 + (x2 - x1) * t, ya = y1 + (y2 - y1) * t;
            float xb = x1 + (x2 - x1) * u, yb = y1 + (y2 - y1) * u;
            c_line(xa + (k & 1 ? 4 : -4), ya, xb + (k & 1 ? 4 : -4), yb, P_ROSE);
        }
        c_circle(x2, y2, 4, P_ROSE);
    }
    for (int p = 0; p < 2; p++) if (pos[p] > 0) {
        float x, y; cell_xy(pos[p], &x, &y);
        c_circle(x + (p ? 5 : -5), y + 3, 6, p ? P_SKY : P_ROSE);
        c_circle(x + (p ? 5 : -5), y + 1, 2, P_CREAM);
    }

    c_rect(264, 32, 198, 220, P_CREAM);
    c_rect_lines(264, 32, 198, 220, 2, P_PLUM);
    c_text_scale("SNAKES &", 276, 44, 2, P_PLUM);
    c_text_scale("LADDERS", 276, 62, 2, P_ROSE);
    c_text_center(die ? TextFormat("%d", die) : "?", 363, 104, 28, P_PLUM);
    c_text_scale(core_two_player() ? "2P LOCAL" : "VS CPU", 276, 154, 1, P_PLUM2);
    c_text_scale(TextFormat("P1 %d", pos[0]), 276, 178, 1, P_ROSE);
    c_text_scale(TextFormat("P2 %d", pos[1]), 276, 194, 1, P_SKY);
    c_text_scale("SPACE ROLL", 276, 224, 1, P_PLUM2);
    if (msg_t > 0) c_text_center("SNAKE OR LADDER", 363, 132, 8, P_ROSE);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 86, 240, 96, P_CREAM);
        c_rect_lines(120, 86, 240, 96, 3, P_PLUM);
        c_text_center(won ? "P1 WINS" : "P2 WINS", 240, 102, 24, won ? P_SAGE : P_SKY);
        c_text_center("R TO PLAY AGAIN", 240, 150, 8, P_PLUM2);
    }
}

const char *snakes_kit_hud(void) {
    return TextFormat("P1 %d   P2 %d   %s", pos[0], pos[1],
                      over ? (won ? "P1 WINS" : "P2 WINS") : turn == 0 ? "P1 ROLL" : core_two_player() ? "P2 ROLL" : "CPU");
}
