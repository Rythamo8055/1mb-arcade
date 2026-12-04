#include "oldmaid_kit.h"
#include "card_kit.h"
#include <string.h>
#include <stdio.h>

static int hand[2][26], count[2], turn;
static float cpu_t, msg_t;
static char msg[40];
static bool over, won;

static void remove_pairs(int p) {
    for (int i = 0; i < count[p]; i++) for (int j = i + 1; j < count[p]; j++)
        if (hand[p][i] % 13 == hand[p][j] % 13) {
            for (int k = j; k < count[p] - 1; k++) hand[p][k] = hand[p][k + 1];
            count[p]--;
            for (int k = i; k < count[p] - 1; k++) hand[p][k] = hand[p][k + 1];
            count[p]--;
            i = -1; break;
        }
}

void oldmaid_kit_init(void) {
    int deck[51], n = 0;
    for (int i = 0; i < 52; i++) if (i != 11) deck[n++] = i;
    card_shuffle(deck, 51);
    count[0] = count[1] = 0;
    for (int i = 0; i < 51; i++) hand[i & 1][count[i & 1]++] = deck[i];
    remove_pairs(0); remove_pairs(1);
    turn = 0; cpu_t = 0; msg_t = 1.2f; over = won = false;
    if (count[0] == 0 || count[1] == 0) {
        over = true;
        won = count[0] == 0;
        c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
        snprintf(msg, sizeof msg, "DEALT OUT");
        return;
    }
    snprintf(msg, sizeof msg, "P1 DRAWS");
}

static void transfer(int from, int idx) {
    int p = 1 - from;
    hand[p][count[p]++] = hand[from][idx];
    for (int k = idx; k < count[from] - 1; k++) hand[from][k] = hand[from][k + 1];
    count[from]--;
    remove_pairs(p);
    c_sfx(SFX_TICK);
    if (count[from] == 0 || count[p] == 0) {
        over = true;
        won = count[from] == 0 ? from == 0 : p == 0;
        c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
        return;
    }
    turn = from;
    cpu_t = 0.7f;
    snprintf(msg, sizeof msg, p == 0 ? "P1 DREW" : "P2 DREW");
}

void oldmaid_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) oldmaid_kit_init();
        return;
    }
    if (in.restart) { oldmaid_kit_init(); return; }
    if (msg_t > 0) msg_t -= dt;
    if (turn == 1 && !core_two_player()) {
        cpu_t -= dt;
        if (cpu_t <= 0 && count[0]) transfer(0, (int)(core_rnd() % count[0]));
        return;
    }
    if (!in.mouse_left) return;
    if (turn == 0) {
        if (in.mouse_gy >= 20 && in.mouse_gy < 56 && count[1]) {
            int x = (SCREEN_W - count[1] * 24) / 2;
            int i = (int)(in.mouse_gx - x) / 24;
            if (i >= 0 && i < count[1]) transfer(1, i);
        }
    } else {
        if (in.mouse_gy >= 214 && in.mouse_gy < 250 && count[0]) {
            int x = (SCREEN_W - count[0] * 26) / 2;
            int i = (int)(in.mouse_gx - x) / 26;
            if (i >= 0 && i < count[0]) transfer(0, i);
        }
    }
}

void oldmaid_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    bool show0 = !core_two_player() || turn == 0;
    bool show1 = core_two_player() && turn == 1;
    int x0 = (SCREEN_W - count[1] * 24) / 2;
    for (int i = 0; i < count[1]; i++) card_draw(x0 + i * 24, 20, 22, 36, hand[1][i], show1);
    x0 = (SCREEN_W - count[0] * 26) / 2;
    for (int i = 0; i < count[0]; i++) card_draw(x0 + i * 26, 214, 24, 36, hand[0][i], show0);
    c_text_center(msg, 240, 100, 12, P_PLUM);
    c_text_scale(TextFormat("P1 %d", count[0]), 18, 120, 1, P_ROSE);
    c_text_scale(TextFormat("P2 %d", count[1]), 18, 136, 1, P_SKY);
    c_text_center(turn == 0 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU",
                  240, 180, 8, P_PLUM2);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 84, 240, 100, P_CREAM);
        c_rect_lines(120, 84, 240, 100, 3, P_PLUM);
        c_text_center(won ? "P1 WINS" : "P2 WINS", 240, 100, 24, won ? P_SAGE : P_SKY);
        c_text_center("OLD MAID LEFT", 240, 140, 8, P_ROSE);
        c_text_center("R TO PLAY AGAIN", 240, 158, 8, P_PLUM2);
    }
}

const char *oldmaid_kit_hud(void) {
    return TextFormat("P1 %d   P2 %d   %s", count[0], count[1],
                      over ? "DONE" : turn == 0 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU");
}
