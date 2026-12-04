#include "gofish_kit.h"
#include "card_kit.h"
#include <string.h>
#include <stdio.h>

static int hand[2][20], count[2], books[2], turn, deck[52], deck_n;
static float cpu_t, msg_t;
static char msg[40];
static bool over, won;

static void remove_books(int p) {
    for (int r = 0; r < 13; r++) {
        int n = 0;
        for (int i = 0; i < count[p]; i++) if (hand[p][i] % 13 == r) n++;
        if (n == 4) {
            int w = 0;
            for (int i = 0; i < count[p]; i++) if (hand[p][i] % 13 != r) hand[p][w++] = hand[p][i];
            count[p] = w; books[p]++;
            c_sfx(SFX_SCORE);
        }
    }
}

static void draw_card(int p) {
    if (deck_n <= 0 || count[p] >= 20) return;
    hand[p][count[p]++] = deck[--deck_n];
    remove_books(p);
}

void gofish_kit_init(void) {
    for (int i = 0; i < 52; i++) deck[i] = i;
    card_shuffle(deck, 52);
    deck_n = 52; count[0] = count[1] = 0; books[0] = books[1] = 0;
    for (int i = 0; i < 7; i++) for (int p = 0; p < 2; p++) hand[p][count[p]++] = deck[--deck_n];
    remove_books(0); remove_books(1);
    turn = 0; cpu_t = 0; msg_t = 1.2f; over = won = false;
    snprintf(msg, sizeof msg, "P1 TO ASK");
}

static void ask(int p, int rank) {
    int q = 1 - p, got = 0;
    for (int i = 0; i < count[q]; i++) if (hand[q][i] % 13 == rank) got++;
    if (got) {
        int moved[4], m = 0, w = 0;
        for (int i = 0; i < count[q]; i++) {
            if (hand[q][i] % 13 == rank) moved[m++] = hand[q][i];
            else hand[q][w++] = hand[q][i];
        }
        count[q] = w;
        for (int i = 0; i < m; i++) hand[p][count[p]++] = moved[i];
        remove_books(p);
        snprintf(msg, sizeof msg, got > 1 ? "GOT %d CARDS" : "GOT A CARD", got);
        c_sfx(SFX_COIN);
    } else {
        int before = deck_n ? deck[deck_n - 1] % 13 : -1;
        draw_card(p);
        snprintf(msg, sizeof msg, "GO FISH");
        if (before == rank && deck_n > 0) snprintf(msg, sizeof msg, "LUCKY FISH");
        else turn = q;
        c_sfx(SFX_TICK);
    }
    if (books[0] + books[1] >= 13 || deck_n == 0 || count[0] == 0 || count[1] == 0) {
        over = true; won = books[0] > books[1]; c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
    }
    if (turn == 1 && !core_two_player()) cpu_t = 0.7f;
    msg_t = 1.1f;
}

void gofish_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) gofish_kit_init();
        return;
    }
    if (in.restart) { gofish_kit_init(); return; }
    if (deck_n == 0) {
        over = true; won = books[0] > books[1];
        c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
        return;
    }
    if (count[turn] == 0) {
        draw_card(turn);
        if (deck_n == 0) {
            over = true; won = books[0] > books[1];
            c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
            return;
        }
    }
    if (msg_t > 0) msg_t -= dt;
    if (turn == 1 && !core_two_player()) {
        cpu_t -= dt;
        if (cpu_t <= 0 && count[1]) ask(1, hand[1][core_rnd() % count[1]] % 13);
        return;
    }
    float hy = core_two_player() ? (turn == 0 ? 214 : 20) : 214;
    if (in.mouse_left && in.mouse_gy >= hy && in.mouse_gy < hy + 36 && count[turn] > 0) {
        int x = (SCREEN_W - count[turn] * 26) / 2;
        int i = (int)(in.mouse_gx - x) / 26;
        if (i >= 0 && i < count[turn]) ask(turn, hand[turn][i] % 13);
    }
}

void gofish_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_SAGE);
    c_rect(10, 8, 460, 248, (Color){ 168, 216, 201, 100 });
    bool show0 = !core_two_player() || turn == 0;
    bool show1 = core_two_player() && turn == 1;
    for (int p = 0; p < 2; p++) {
        int n = count[p];
        float x0 = (SCREEN_W - n * 26) * 0.5f;
        float y = p == 0 ? 214 : 20;
        bool face = p == 0 ? show0 : show1;
        for (int i = 0; i < n; i++)
            card_draw(x0 + i * 26, y, 24, 36, hand[p][i], face);
    }
    c_text_scale(TextFormat("P1 BOOKS %d", books[0]), 18, 76, 1, P_PLUM);
    c_text_scale(TextFormat("P2 BOOKS %d", books[1]), 18, 88, 1, P_SKY);
    c_text_center(msg, 240, 132, 12, P_PLUM);
    c_text_center(TextFormat("DECK %d", deck_n), 240, 156, 8, P_PLUM2);
    c_text_center(turn == 0 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU",
                  240, 176, 8, P_ROSE);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 86, 240, 96, P_CREAM);
        c_rect_lines(120, 86, 240, 96, 3, P_PLUM);
        c_text_center(books[0] == books[1] ? "DRAW" : won ? "P1 WINS" : "P2 WINS", 240, 102, 24,
                      won ? P_SAGE : P_SKY);
        c_text_center(TextFormat("%d - %d BOOKS", books[0], books[1]), 240, 140, 8, P_PLUM);
        c_text_center("R TO PLAY AGAIN", 240, 158, 8, P_PLUM2);
    }
}

const char *gofish_kit_hud(void) {
    return TextFormat("P1 %d   P2 %d   %s", books[0], books[1],
                      over ? "DONE" : turn == 0 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU");
}
