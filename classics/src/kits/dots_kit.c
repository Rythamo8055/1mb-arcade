#include "dots_kit.h"
#include <string.h>
#include <math.h>

#define D 6
#define CELL 40
#define OX 140
#define OY 32

static unsigned char h[D][D - 1], v[D - 1][D];
static unsigned char box[D - 1][D - 1];
static int turn, score[2];
static float cpu_t;
static bool over;

static bool complete(int x, int y) {
    return h[y][x] && h[y + 1][x] && v[y][x] && v[y][x + 1];
}

void dots_kit_init(void) {
    memset(h, 0, sizeof h); memset(v, 0, sizeof v); memset(box, 0, sizeof box);
    turn = 1; score[0] = score[1] = 0; cpu_t = 0; over = false;
}

static int count_boxes(void) {
    int n = 0;
    for (int y = 0; y < D - 1; y++) for (int x = 0; x < D - 1; x++) if (box[y][x]) n++;
    return n;
}

static int claim(int type, int x, int y) {
    if (type == 0) {
        if (x < 0 || x >= D - 1 || y < 0 || y >= D || h[y][x]) return -1;
        h[y][x] = (unsigned char)turn;
    } else {
        if (x < 0 || x >= D || y < 0 || y >= D - 1 || v[y][x]) return -1;
        v[y][x] = (unsigned char)turn;
    }
    int got = 0;
    if (type == 0) {
        if (y > 0 && complete(x, y - 1) && !box[y - 1][x]) { box[y - 1][x] = (unsigned char)turn; got++; }
        if (y < D - 1 && complete(x, y) && !box[y][x]) { box[y][x] = (unsigned char)turn; got++; }
    } else {
        if (x > 0 && complete(x - 1, y) && !box[y][x - 1]) { box[y][x - 1] = (unsigned char)turn; got++; }
        if (x < D - 1 && complete(x, y) && !box[y][x]) { box[y][x] = (unsigned char)turn; got++; }
    }
    if (got) { score[turn - 1] += got; c_sfx(SFX_SCORE); }
    else { turn = 3 - turn; c_sfx(SFX_TICK); }
    if (count_boxes() == (D - 1) * (D - 1)) {
        over = true;
        c_sfx(SFX_LEVEL);
    }
    if (turn == 2 && !core_two_player()) cpu_t = 0.5f;
    return got;
}

static void cpu_move(void) {
    for (int y = 0; y < D; y++) for (int x = 0; x < D - 1; x++) if (!h[y][x]) {
        h[y][x] = (unsigned char)turn;
        bool good = (y > 0 && complete(x, y - 1)) || (y < D - 1 && complete(x, y));
        h[y][x] = 0;
        if (good) { claim(0, x, y); return; }
    }
    for (int y = 0; y < D - 1; y++) for (int x = 0; x < D; x++) if (!v[y][x]) {
        v[y][x] = (unsigned char)turn;
        bool good = (x > 0 && complete(x - 1, y)) || (x < D - 1 && complete(x, y));
        v[y][x] = 0;
        if (good) { claim(1, x, y); return; }
    }
    int total = 0;
    for (int y = 0; y < D; y++) for (int x = 0; x < D - 1; x++) if (!h[y][x]) total++;
    for (int y = 0; y < D - 1; y++) for (int x = 0; x < D; x++) if (!v[y][x]) total++;
    if (!total) return;
    int pick = (int)(core_rnd() % total);
    for (int y = 0; y < D; y++) for (int x = 0; x < D - 1; x++) if (!h[y][x]) {
        if (!pick--) { claim(0, x, y); return; }
    }
    for (int y = 0; y < D - 1; y++) for (int x = 0; x < D; x++) if (!v[y][x]) {
        if (!pick--) { claim(1, x, y); return; }
    }
}

void dots_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) dots_kit_init();
        return;
    }
    if (in.restart) { dots_kit_init(); return; }
    if (turn == 2 && !core_two_player()) {
        cpu_t -= dt;
        if (cpu_t <= 0) { cpu_move(); cpu_t = 0.5f; }
        return;
    }
    if (!in.mouse_left) return;
    int bt = -1, bx = 0, by = 0;
    float bd = 12;
    for (int y = 0; y < D; y++) for (int x = 0; x < D - 1; x++) {
        float x0 = OX + x * CELL, y0 = OY + y * CELL;
        float d = fabsf(in.mouse_gy - y0);
        if (in.mouse_gx >= x0 - 4 && in.mouse_gx <= x0 + CELL + 4 && d < bd) {
            bd = d; bt = 0; bx = x; by = y;
        }
    }
    for (int y = 0; y < D - 1; y++) for (int x = 0; x < D; x++) {
        float x0 = OX + x * CELL, y0 = OY + y * CELL;
        float d = fabsf(in.mouse_gx - x0);
        if (in.mouse_gy >= y0 - 4 && in.mouse_gy <= y0 + CELL + 4 && d < bd) {
            bd = d; bt = 1; bx = x; by = y;
        }
    }
    if (bt >= 0) claim(bt, bx, by);
}

void dots_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(OX - 12, OY - 12, (D - 1) * CELL + 24, (D - 1) * CELL + 24, P_CREAM);
    c_rect_lines(OX - 12, OY - 12, (D - 1) * CELL + 24, (D - 1) * CELL + 24, 3, P_PLUM);
    for (int y = 0; y < D - 1; y++) for (int x = 0; x < D - 1; x++) if (box[y][x]) {
        Color c = box[y][x] == 1 ? P_ROSE : P_SKY;
        c_rect(OX + x * CELL + 4, OY + y * CELL + 4, CELL - 8, CELL - 8, c);
    }
    for (int y = 0; y < D; y++) for (int x = 0; x < D - 1; x++) if (h[y][x]) {
        Color c = h[y][x] == 1 ? P_ROSE : P_SKY;
        c_rect(OX + x * CELL + 3, OY + y * CELL - 2, CELL - 6, 4, c);
    }
    for (int y = 0; y < D - 1; y++) for (int x = 0; x < D; x++) if (v[y][x]) {
        Color c = v[y][x] == 1 ? P_ROSE : P_SKY;
        c_rect(OX + x * CELL - 2, OY + y * CELL + 3, 4, CELL - 6, c);
    }
    for (int y = 0; y < D; y++) for (int x = 0; x < D; x++)
        c_circle(OX + x * CELL, OY + y * CELL, 4, P_PLUM);
    c_text_scale("DOTS", 18, 80, 1, P_PLUM);
    c_text_scale("BOXES", 18, 92, 1, P_ROSE);
    c_text_scale(TextFormat("P1 %d", score[0]), 18, 120, 1, P_ROSE);
    c_text_scale(TextFormat("P2 %d", score[1]), 18, 136, 1, P_SKY);
    c_text_center(over ? (score[0] >= score[1] ? "P1 WINS" : "P2 WINS") :
                  (turn == 1 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU"),
                  240, 252, 8, P_PLUM2);
    if (over) {
        c_rect(120, 86, 240, 96, P_CREAM);
        c_rect_lines(120, 86, 240, 96, 3, P_PLUM);
        c_text_center(score[0] >= score[1] ? "P1 WINS" : "P2 WINS", 240, 102, 24, P_SAGE);
        c_text_center(TextFormat("%d - %d", score[0], score[1]), 240, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", 240, 158, 8, P_PLUM2);
    }
}

const char *dots_kit_hud(void) {
    return TextFormat("P1 %d   P2 %d   %s", score[0], score[1],
                      over ? "DONE" : turn == 1 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU");
}
