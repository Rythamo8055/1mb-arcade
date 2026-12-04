#include "mancala_kit.h"
#include <string.h>

static int cup[14], turn;
static float cpu_t;
static bool over, won;
static float msg_t;

static bool own(int i, int p) { return p == 0 ? (i >= 0 && i <= 5) : (i >= 7 && i <= 12); }

void mancala_kit_init(void) {
    for (int i = 0; i < 14; i++) cup[i] = (i == 6 || i == 13) ? 0 : 4;
    turn = 0; cpu_t = 0; over = won = false; msg_t = 0;
}

static void finish(void) {
    over = true;
    int a = 0, b = 0;
    for (int i = 0; i < 6; i++) a += cup[i];
    for (int i = 7; i < 13; i++) b += cup[i];
    cup[6] += a; cup[13] += b;
    won = cup[6] > cup[13];
    c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
}

static void sow(int i) {
    int p = turn;
    int store = p ? 13 : 6, opp = p ? 6 : 13;
    int hand = cup[i];
    cup[i] = 0;
    while (hand > 0) {
        i = (i + 1) % 14;
        if (i == opp) continue;
        cup[i]++; hand--;
    }
    if (i == store) { msg_t = 0.8f; c_sfx(SFX_SCORE); }
    else if (own(i, p) && cup[i] == 1) {
        int j = 12 - i;
        if (cup[j]) {
            cup[store] += cup[j] + 1;
            cup[j] = 0;
            cup[i] = 0;
            c_sfx(SFX_COIN);
        }
    }
    int left = 0, right = 0;
    for (int k = 0; k < 6; k++) left += cup[k];
    for (int k = 7; k < 13; k++) right += cup[k];
    if (!left || !right) { finish(); return; }
    if (i != store) { turn ^= 1; cpu_t = 0.6f; }
    else c_sfx(SFX_TICK);
}

void mancala_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) mancala_kit_init();
        return;
    }
    if (in.restart) { mancala_kit_init(); return; }
    if (msg_t > 0) msg_t -= dt;
    if (turn == 1 && !core_two_player()) {
        cpu_t -= dt;
        if (cpu_t <= 0) {
            int best = -1, bn = 0;
            for (int i = 7; i <= 12; i++) if (cup[i] > bn) { bn = cup[i]; best = i; }
            if (best >= 0) sow(best);
        }
        return;
    }
    if (!in.mouse_left) return;
    if (in.mouse_gx >= 60 && in.mouse_gx < 420) {
        int x = (int)((in.mouse_gx - 63) / 54);
        if (x < 0) x = 0;
        if (x > 5) x = 5;
        int y = in.mouse_gy >= 140 ? 1 : 0;
        if (x >= 0 && x < 6) {
            int i = y == 1 ? x : 12 - x;
            if (own(i, turn) && cup[i]) sow(i);
            else c_sfx(SFX_ERROR);
        }
    }
}

void mancala_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_CREAM2);
    c_rect(20, 55, 440, 190, P_PEACH);
    c_rect_lines(20, 55, 440, 190, 3, P_PLUM);
    c_rect(24, 76, 54, 148, P_SAGE);
    c_rect(402, 76, 54, 148, P_SAGE);
    c_text_center_scale("P2", 51, 60, 1, P_SKY);
    c_text_center_scale("P1", 429, 60, 1, P_ROSE);
    for (int x = 0; x < 6; x++) {
        c_circle(90 + x * 54, 100, 22, P_SAGE);
        c_circle(90 + x * 54, 188, 22, P_SAGE);
        for (int k = 0; k < cup[12 - x]; k++)
            c_circle(82 + x * 54 + (k % 3) * 7, 94 + (k / 3) * 6, 2, P_SKY);
        for (int k = 0; k < cup[x]; k++)
            c_circle(82 + x * 54 + (k % 3) * 7, 182 + (k / 3) * 6, 2, P_ROSE);
        c_text_center_scale(TextFormat("%d", cup[12 - x]), 90 + x * 54, 102, 1, P_PLUM);
        c_text_center_scale(TextFormat("%d", cup[x]), 90 + x * 54, 190, 1, P_PLUM);
    }
    c_text_center_scale(TextFormat("%d", cup[13]), 51, 150, 2, P_CREAM);
    c_text_center_scale(TextFormat("%d", cup[6]), 429, 150, 2, P_CREAM);

    c_text_scale(core_two_player() ? "2P LOCAL" : "VS CPU", 22, 18, 1, P_PLUM2);
    c_text_center(turn == 0 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU",
                  240, 30, 12, P_PLUM);
    if (msg_t > 0) c_text_center("EXTRA TURN", 240, 46, 8, P_ROSE);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 86, 240, 96, P_CREAM);
        c_rect_lines(120, 86, 240, 96, 3, P_PLUM);
        c_text_center(cup[6] == cup[13] ? "DRAW" : won ? "P1 WINS" : "P2 WINS", 240, 102, 24,
                      won ? P_SAGE : P_SKY);
        c_text_center(TextFormat("%d - %d", cup[6], cup[13]), 240, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", 240, 158, 8, P_PLUM2);
    }
}

const char *mancala_kit_hud(void) {
    return TextFormat("P1 %d   P2 %d   %s", cup[6], cup[13],
                      over ? "DONE" : turn == 0 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU");
}
