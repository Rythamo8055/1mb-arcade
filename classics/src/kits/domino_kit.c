#include "domino_kit.h"
#include <string.h>
#include <stdio.h>

static int ta[28], tb[28], hand[2][7], count[2], chain[28], chain_n, left, right;
static int turn;
static float cpu_t, pass_t;
static char msg[40];
static bool over, won;

static int pips(int p) {
    int s = 0;
    for (int i = 0; i < count[p]; i++) s += ta[hand[p][i]] + tb[hand[p][i]];
    return s;
}

static bool can_play(int t) {
    return chain_n == 0 || ta[t] == left || tb[t] == left || ta[t] == right || tb[t] == right;
}

static bool any_playable(int p) {
    for (int i = 0; i < count[p]; i++) if (can_play(hand[p][i])) return true;
    return false;
}

static void play(int p, int idx) {
    int t = hand[p][idx];
    if (chain_n == 0) { left = ta[t]; right = tb[t]; }
    else if (tb[t] == left) left = ta[t];
    else if (ta[t] == left) left = tb[t];
    else if (ta[t] == right) right = tb[t];
    else if (tb[t] == right) right = ta[t];
    else { c_sfx(SFX_ERROR); return; }
    chain[chain_n++] = t;
    for (int k = idx; k < count[p] - 1; k++) hand[p][k] = hand[p][k + 1];
    count[p]--;
    c_sfx(SFX_LOCK);
    snprintf(msg, sizeof msg, p == 0 ? "P1 PLAYED" : "P2 PLAYED");
    if (count[p] == 0) { over = true; won = p == 0; c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER); return; }
    turn = 1 - p;
    cpu_t = 0.6f;
    pass_t = 0.6f;
}

static void pass_turn(void) {
    int q = 1 - turn;
    if (!any_playable(q)) {
        over = true; won = pips(0) < pips(1);
        c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
        snprintf(msg, sizeof msg, "BLOCKED");
    } else {
        turn = q; cpu_t = 0.6f; pass_t = 0.6f;
        snprintf(msg, sizeof msg, "PASS");
        c_sfx(SFX_TICK);
    }
}

static void cpu_turn(void) {
    for (int i = 0; i < count[1]; i++) if (can_play(hand[1][i])) { play(1, i); return; }
}

void domino_kit_init(void) {
    int n = 0;
    for (int a = 0; a <= 6; a++) for (int b = a; b <= 6; b++) { ta[n] = a; tb[n] = b; n++; }
    int deck0[28];
    for (int i = 0; i < 28; i++) deck0[i] = i;
    for (int i = 27; i > 0; i--) {
        int j = (int)(core_rnd() % (unsigned)(i + 1));
        int t = deck0[i]; deck0[i] = deck0[j]; deck0[j] = t;
    }
    count[0] = count[1] = 0; chain_n = 0; turn = 0; over = won = false; cpu_t = pass_t = 0;
    for (int i = 0; i < 7; i++) { hand[0][count[0]++] = deck0[i]; hand[1][count[1]++] = deck0[i + 7]; }
    left = right = -1;

    // The opening tile is the highest double held, or the highest tile if
    // neither player has a double. This is a standard lead variation.
    int bp = -1, bi = -1, bv = -1;
    for (int p = 0; p < 2; p++) for (int i = 0; i < count[p]; i++) {
        int t = hand[p][i];
        int v = ta[t] == tb[t] ? 1000 + ta[t] : ta[t] + tb[t];
        if (v > bv) { bv = v; bp = p; bi = i; }
    }
    if (bi >= 0) {
        turn = bp;
        play(bp, bi);
        snprintf(msg, sizeof msg, bp == 0 ? "P1 LED" : "P2 LED");
    }
}

void domino_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm || in.action) domino_kit_init();
        return;
    }
    if (in.restart) { domino_kit_init(); return; }
    if (!any_playable(turn)) {
        pass_t -= dt;
        if (pass_t <= 0) pass_turn();
        return;
    }
    if (turn == 1 && !core_two_player()) {
        cpu_t -= dt;
        if (cpu_t <= 0) cpu_turn();
        return;
    }
    if (turn == 0 && in.mouse_left && in.mouse_gy >= 214 && in.mouse_gy < 252) {
        int x0 = (SCREEN_W - count[0] * 32) / 2;
        int i = (int)(in.mouse_gx - x0) / 32;
        if (i >= 0 && i < count[0]) {
            if (can_play(hand[0][i])) play(0, i);
            else c_sfx(SFX_ERROR);
        }
    }
    if (core_two_player() && turn == 1 && in.mouse_left && in.mouse_gy >= 20 && in.mouse_gy < 58) {
        int x0 = (SCREEN_W - count[1] * 32) / 2;
        int i = (int)(in.mouse_gx - x0) / 32;
        if (i >= 0 && i < count[1] && can_play(hand[1][i])) play(1, i);
    }
}

static void draw_dom(int x, int y, int t, bool up) {
    if (!up) {
        c_rect(x + 1, y + 2, 30, 18, (Color){ 61, 47, 66, 45 });
        c_rect(x, y, 30, 18, P_CREAM);
        c_rect_lines(x, y, 30, 18, 1, P_PLUM2);
        c_rect(x + 3, y + 3, 24, 12, P_PLUM);
        c_rect_lines(x + 3, y + 3, 24, 12, 1, P_LAVENDER);
        return;
    }
    c_rect(x + 1, y + 2, 30, 18, (Color){ 61, 47, 66, 45 });
    c_rect(x, y, 30, 18, P_CREAM);
    c_rect_lines(x, y, 30, 18, 1, P_PLUM2);
    c_rect(x + 15, y + 2, 1, 14, P_PLUM2);
    int pips[7][6] = {
        { 0 }, { 4 }, { 0, 8 }, { 0, 4, 8 }, { 0, 2, 6, 8 },
        { 0, 2, 4, 6, 8 }, { 0, 2, 3, 5, 6, 8 }
    };
    int n1 = ta[t], n2 = tb[t];
    for (int k = 0; k < n1; k++) {
        int p = pips[n1][k];
        c_rect(x + 4 + (p % 3) * 4, y + 4 + (p / 3) * 4, 2, 2, P_PLUM);
    }
    for (int k = 0; k < n2; k++) {
        int p = pips[n2][k];
        c_rect(x + 19 + (p % 3) * 4, y + 4 + (p / 3) * 4, 2, 2, P_PLUM);
    }
}

void domino_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(20, 10, 440, 248, (Color){ 168, 216, 201, 90 });
    int n = chain_n > 10 ? 10 : chain_n;
    float x0 = 240 - n * 16;
    for (int i = 0; i < n; i++) draw_dom(x0 + i * 32, 100, chain[chain_n - n + i], true);
    c_text_scale(chain_n ? TextFormat("L %d", left) : "EMPTY", 20, 70, 1, P_PLUM2);
    c_text_scale(chain_n ? TextFormat("R %d", right) : "", 420, 70, 1, P_PLUM2);
    c_text_center(msg, 240, 60, 8, P_PLUM);
    c_text_center("NO DRAW", 420, 30, 8, P_PLUM2);
    c_text_scale(TextFormat("P1 %d", count[0]), 20, 120, 1, P_ROSE);
    c_text_scale(TextFormat("P2 %d", count[1]), 20, 136, 1, P_SKY);

    bool show0 = !core_two_player() || turn == 0;
    bool show1 = core_two_player() && turn == 1;
    x0 = (SCREEN_W - count[0] * 32) / 2;
    for (int i = 0; i < count[0]; i++) draw_dom(x0 + i * 32, 214, hand[0][i], show0);
    x0 = (SCREEN_W - count[1] * 32) / 2;
    for (int i = 0; i < count[1]; i++) draw_dom(x0 + i * 32, 20, hand[1][i], show1);
    c_text_center(turn == 0 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU",
                  240, 196, 8, P_PLUM2);
    if (over) {
        bool tie = pips(0) == pips(1);
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 84, 240, 100, P_CREAM);
        c_rect_lines(120, 84, 240, 100, 3, P_PLUM);
        c_text_center(tie ? "DRAW" : won ? "P1 WINS" : "P2 WINS", 240, 100, 24,
                      tie ? P_BUTTER : won ? P_SAGE : P_SKY);
        c_text_center(TextFormat("%d - %d PIPS", pips(0), pips(1)), 240, 140, 8, P_PLUM);
        c_text_center("R TO PLAY AGAIN", 240, 158, 8, P_PLUM2);
    }
}

const char *domino_kit_hud(void) {
    return TextFormat("P1 %d   P2 %d   %s", count[0], count[1],
                      over ? "DONE" : turn == 0 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU");
}
