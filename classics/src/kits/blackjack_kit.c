#include <stdio.h>
#include "blackjack_kit.h"
#include <string.h>

typedef struct { int c[12], n, bet; bool done, doubled, split; } Hand;

static int deck[416], di, bank, phase, hands, cur;
static Hand ph[2];
static int dh[12], dn;
static char msg[24];

static int rank(int card) { return (card % 13) + 1; }
static int suit(int card) { return (card / 13) & 3; }

static void shuffle(void) {
    for (int i = 0; i < 416; i++) deck[i] = i % 52;
    for (int i = 415; i > 0; i--) {
        int j = core_rnd() % (i + 1);
        int t = deck[i]; deck[i] = deck[j]; deck[j] = t;
    }
    di = 0;
}

static int draw_card(void) {
    if (di >= 416) shuffle();
    return deck[di++];
}

static int value(int *c, int n) {
    int s = 0, a = 0;
    for (int i = 0; i < n; i++) {
        int r = rank(c[i]);
        if (r == 1) { s += 1; a++; }
        else if (r > 10) s += 10;
        else s += r;
    }
    if (a && s + 10 <= 21) s += 10;
    return s;
}

static bool blackjack(Hand *h) { return h->n == 2 && value(h->c, h->n) == 21; }

static void settle(void) {
    int dv = value(dh, dn);
    int wins = 0, pushes = 0, losses = 0;
    for (int i = 0; i < hands; i++) {
        Hand *h = &ph[i];
        int pv = value(h->c, h->n);
        if (pv > 21) { losses++; continue; }
        if (blackjack(h) && dn == 2 && dv == 21) {
            bank += h->bet;
            pushes++;
        } else if (blackjack(h)) {
            bank += h->bet + h->bet * 3 / 2;
            wins++;
        } else if (dn == 2 && dv == 21) {
            losses++;
        } else if (dv > 21 || pv > dv) {
            bank += h->bet * 2;
            wins++;
        } else if (pv == dv) {
            bank += h->bet;
            pushes++;
        } else losses++;
    }
    if (wins && !losses) snprintf(msg, sizeof(msg), "WIN +%d", wins);
    else if (!wins && !losses) snprintf(msg, sizeof(msg), "PUSH");
    else if (!wins) snprintf(msg, sizeof(msg), "DEALER WINS");
    else snprintf(msg, sizeof(msg), "MIXED");
    phase = 3;
    c_sfx(wins ? SFX_SCORE : SFX_GAME_OVER);
}

static void dealer_play(void) {
    while (value(dh, dn) < 17) dh[dn++] = draw_card();
    settle();
}

static void deal(void) {
    if (bank < 10) { snprintf(msg, sizeof(msg), "OUT OF CHIPS"); phase = 3; return; }
    memset(ph, 0, sizeof ph);
    hands = 1; cur = 0; dn = 0;
    bank -= 10;
    ph[0].bet = 10;
    for (int i = 0; i < 2; i++) {
        ph[0].c[ph[0].n++] = draw_card();
        dh[dn++] = draw_card();
    }
    phase = 1;
    if (blackjack(&ph[0]) || (dn == 2 && value(dh, dn) == 21)) {
        if (!(dn == 2 && value(dh, dn) == 21)) {
            // Player natural: pay immediately.
            bank += ph[0].bet + ph[0].bet * 3 / 2;
            snprintf(msg, sizeof(msg), "BLACKJACK!");
            phase = 3;
            c_sfx(SFX_SCORE);
        } else {
            // Both natural: push.
            bank += ph[0].bet;
            snprintf(msg, sizeof(msg), "PUSH");
            phase = 3;
        }
    }
}

static void next_hand(void) {
    ph[cur].done = true;
    cur++;
    if (cur >= hands) dealer_play();
}

static void hit(void) {
    Hand *h = &ph[cur];
    if (h->done) return;
    h->c[h->n++] = draw_card();
    c_sfx(SFX_TICK);
    if (value(h->c, h->n) > 21) next_hand();
}

static void stand(void) {
    if (!ph[cur].done) next_hand();
}

static void double_down(void) {
    Hand *h = &ph[cur];
    if (h->n != 2 || h->split || bank < h->bet) return;
    bank -= h->bet;
    h->bet *= 2;
    h->doubled = true;
    h->c[h->n++] = draw_card();
    c_sfx(SFX_HIT);
    next_hand();
}

static void split_hand(void) {
    if (hands > 1) return;
    Hand *h = &ph[0];
    if (h->n != 2 || rank(h->c[0]) != rank(h->c[1]) || bank < h->bet) return;
    bank -= h->bet;
    Hand *b = &ph[1];
    memset(b, 0, sizeof *b);
    b->bet = h->bet;
    b->split = true;
    h->split = true;
    b->c[b->n++] = h->c[1];
    h->n = 1;
    h->c[h->n++] = draw_card();
    b->c[b->n++] = draw_card();
    hands = 2;
    if (rank(h->c[0]) == 1) { h->done = true; b->done = true; dealer_play(); }
    c_sfx(SFX_COIN);
}

void blackjack_kit_init(void) {
    shuffle();
    bank = 500; phase = 0; hands = 1; cur = 0; dn = 0;
    memset(ph, 0, sizeof ph);
    snprintf(msg, sizeof(msg), "PLACE BET");
}

void blackjack_kit_update(Input in, float dt) {
    (void)dt;
    if (in.restart) { blackjack_kit_init(); return; }
    if (phase == 0 || phase == 3) {
        if (in.confirm || in.action || in.mouse_left) deal();
        return;
    }
    if (phase == 1) {
        if (in.h_key) hit();
        else if (in.s_key) stand();
        else if (in.d_key) double_down();
        else if (in.p_key) split_hand();
    }
}

static void card(int x, int y, int c, bool hidden) {
    float w = 34, h = 48;
    c_rect(x + 2, y + 3, w, h, (Color){ 61, 47, 66, 55 });
    c_rect(x, y, w, h, hidden ? P_LAVENDER : P_CREAM);
    c_rect_lines(x, y, w, h, 2, P_PLUM);
    if (hidden) {
        for (int i = 0; i < 3; i++) c_rect_lines(x + 6 + i * 7, y + 6, w - 12 - i * 14, h - 12, 1, P_PLUM2);
        return;
    }
    int r = rank(c);
    const char *face = r == 1 ? "A" : r == 11 ? "J" : r == 12 ? "Q" : r == 13 ? "K" : TextFormat("%d", r);
    Color col = (suit(c) == 1 || suit(c) == 2) ? P_ROSE : P_PLUM;
    c_text_scale(face, x + 5, y + 5, 2, col);
    const char *su = suit(c) == 0 ? "S" : suit(c) == 1 ? "H" : suit(c) == 2 ? "D" : "C";
    c_text_center(su, x + w * 0.5f, y + 29, 8, col);
}

void blackjack_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(20, 26, SCREEN_W - 40, 210, (Color){ 128, 168, 146, 70 });
    c_rect_lines(20, 26, SCREEN_W - 40, 210, 2, P_PLUM2);

    c_text("DEALER", 30, 34, 8, P_PLUM2);
    int dhx = 200 - (dn * 24);
    for (int i = 0; i < dn; i++) card(dhx + i * 26, 46, dh[i], phase == 1 && i == 1);
    if (dn) {
        if (phase == 1) c_text("?", 400, 60, 16, P_PLUM2);
        else c_text(TextFormat("%d", value(dh, dn)), 400, 60, 16, P_PLUM);
    }

    for (int h = 0; h < hands; h++) {
        int n = ph[h].n;
        int x0 = hands == 1 ? 180 : 90 + h * 190;
        for (int i = 0; i < n; i++) card(x0 + i * 26, 170, ph[h].c[i], false);
        if (n) c_text(TextFormat("%d", value(ph[h].c, n)), x0, 228, 12, P_PLUM);
        if (ph[h].bet != 10) c_text(TextFormat("$%d", ph[h].bet), x0, 242, 8, P_PLUM2);
    }

    if (phase == 0) c_text_center("ENTER DEAL", SCREEN_W * 0.5f, 246, 12, P_PLUM);
    if (phase == 3) {
        c_rect(SCREEN_W * 0.5f - 100, 196, 200, 52, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 100, 196, 200, 52, 2, P_PLUM);
        c_text_center(msg, SCREEN_W * 0.5f, 204, 16, P_ROSE);
        c_text_center("ENTER NEXT HAND", SCREEN_W * 0.5f, 228, 8, P_PLUM2);
    }
}

const char *blackjack_kit_hud(void) {
    return TextFormat("BANK $%d   BET $10", bank);
}
