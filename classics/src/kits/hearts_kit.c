#include "hearts_kit.h"
#include "card_kit.h"
#include <string.h>

static int hands[4][13], counts[4], points[4];
static int trick[4], who[4], trick_n, leader, turn, lead_suit, tricks;
static bool hearts_broken, first_trick, over, won;
static float ai_t, hover_x = -1, hover_y = -1;

static int rank(int id) { return id % 13; }
static int suit(int id) { return id / 13; }
static int queen_spades(int id) { return id == 11; }

static bool legal(int p, int idx) {
    int id = hands[p][idx];
    if (trick_n == 0) {
        bool has_plain = false;
        for (int i = 0; i < counts[p]; i++)
            if (suit(hands[p][i]) != 1 && !queen_spades(hands[p][i])) has_plain = true;
        if (first_trick && (suit(id) == 1 || queen_spades(id)) && has_plain) return false;
        if (!hearts_broken && suit(id) == 1) {
            for (int i = 0; i < counts[p]; i++) if (suit(hands[p][i]) != 1) return false;
        }
        return true;
    }
    for (int i = 0; i < counts[p]; i++) if (suit(hands[p][i]) == lead_suit) return suit(id) == lead_suit;
    return true;
}

static void remove_card(int p, int idx) {
    for (int i = idx; i < counts[p] - 1; i++) hands[p][i] = hands[p][i + 1];
    counts[p]--;
}

static void finish_hand(void) {
    int shooter = -1;
    for (int p = 0; p < 4; p++) if (points[p] == 26) shooter = p;
    if (shooter >= 0) {
        for (int p = 0; p < 4; p++) points[p] = 26;
        points[shooter] = 0;
    }
    over = true;
    won = points[0] <= points[1] && points[0] <= points[2] && points[0] <= points[3];
    c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
}

static void finish_trick(void) {
    int best = 0, bs = suit(trick[0]), br = rank(trick[0]);
    for (int i = 1; i < 4; i++) {
        if (suit(trick[i]) == bs && rank(trick[i]) > br) { br = rank(trick[i]); best = i; }
    }
    int winner = who[best];
    int pts = 0;
    for (int i = 0; i < 4; i++) {
        if (suit(trick[i]) == 1) pts++;
        if (queen_spades(trick[i])) pts += 13;
    }
    points[winner] += pts;
    tricks++;
    trick_n = 0;
    first_trick = false;
    leader = turn = winner;
    if (tricks == 13) finish_hand();
    else if (turn != 0) ai_t = 0.55f;
}

static void play(int p, int idx) {
    int id = hands[p][idx];
    if (trick_n == 0) lead_suit = suit(id);
    if (suit(id) == 1) hearts_broken = true;
    trick[trick_n] = id;
    who[trick_n] = p;
    trick_n++;
    remove_card(p, idx);
    if (trick_n == 4) finish_trick();
    else {
        turn = (turn + 1) % 4;
        if (turn != 0) ai_t = 0.55f;
    }
}

static int ai_choose(int p) {
    int best = -1, bestv = 99;
    for (int i = 0; i < counts[p]; i++) if (legal(p, i)) {
        int v = rank(hands[p][i]);
        if (suit(hands[p][i]) == 1) v -= 3;
        if (queen_spades(hands[p][i])) v += 20;
        if (v < bestv) { bestv = v; best = i; }
    }
    return best < 0 ? 0 : best;
}

void hearts_kit_init(void) {
    int deck[52];
    for (int i = 0; i < 52; i++) deck[i] = i;
    card_shuffle(deck, 52);
    memset(counts, 0, sizeof counts);
    memset(points, 0, sizeof points);
    for (int i = 0; i < 52; i++) {
        int p = i % 4;
        hands[p][counts[p]++] = deck[i];
    }
    for (int p = 0; p < 4; p++) card_sort(hands[p], counts[p]);
    trick_n = 0; leader = turn = 0; lead_suit = 0;
    tricks = 0; hearts_broken = first_trick = false;
    over = won = false; ai_t = 0;
    hover_x = hover_y = -1;
}

void hearts_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) hearts_kit_init();
        return;
    }
    if (in.restart) { hearts_kit_init(); return; }
    hover_x = in.mouse_gx; hover_y = in.mouse_gy;

    if (turn != 0) {
        ai_t -= dt;
        if (ai_t > 0) return;
        play(turn, ai_choose(turn));
        return;
    }

    if (in.mouse_left && hover_y >= 214 && hover_y < 258) {
        int i = (int)(hover_x - 46) / 30;
        if (i >= 0 && i < counts[0] && hover_x >= 46 + i * 30 && hover_x < 46 + i * 30 + 28) {
            if (legal(0, i)) play(0, i);
            else c_sfx(SFX_ERROR);
        }
    }
}

static void draw_backs(float x, float y, int n, bool vertical) {
    for (int i = 0; i < 5; i++) {
        float dx = vertical ? 0 : i * 4;
        float dy = vertical ? i * 4 : 0;
        card_draw(x + dx, y + dy, 24, 34, 0, false);
    }
    c_text_center(TextFormat("%d", n), x + 12, y + 38, 8, P_PLUM);
}

void hearts_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_SAGE);
    c_rect(20, 10, 440, 250, (Color){ 168, 216, 201, 120 });

    draw_backs(20, 46, counts[1], true);
    draw_backs(222, 20, counts[2], false);
    draw_backs(430, 46, counts[3], true);

    c_text_scale(TextFormat("WEST %d", points[1]), 20, 28, 1, P_PLUM);
    c_text_scale(TextFormat("NORTH %d", points[2]), 190, 6, 1, P_PLUM);
    c_text_scale(TextFormat("EAST %d", points[3]), 410, 28, 1, P_PLUM);

    static const float tx[4] = { 214, 174, 214, 254 };
    static const float ty[4] = { 154, 124, 94, 124 };
    for (int i = 0; i < trick_n; i++) {
        int p = who[i];
        card_draw(tx[p], ty[p], 34, 46, trick[i], true);
    }

    for (int i = 0; i < counts[0]; i++) {
        float x = 46 + i * 30, y = 214;
        if (hover_x >= x && hover_x < x + 28 && hover_y >= y && hover_y < y + 42 &&
            turn == 0 && legal(0, i)) {
            c_rect_lines(x - 2, y - 2, 32, 46, 2, P_MINT);
        }
        card_draw(x, y, 28, 42, hands[0][i], true);
    }

    if (turn == 0) c_text_center("YOUR TURN", 240, 186, 8, P_PLUM);
    c_text_center(hearts_broken ? "HEARTS BROKEN" : "HEARTS CLOSED",
                  SCREEN_W * 0.5f, 198, 8, P_PLUM2);

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 130, 78, 260, 116, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 130, 78, 260, 116, 3, P_PLUM);
        c_text_center(won ? "LOWEST SCORE" : "HIGH SCORE", SCREEN_W * 0.5f, 94, 24,
                      won ? P_SAGE : P_ROSE);
        c_text_center(TextFormat("YOU %d   %d  %d  %d", points[0], points[1], points[2], points[3]),
                      SCREEN_W * 0.5f, 136, 8, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 156, 8, P_PLUM2);
    }
}

const char *hearts_kit_hud(void) {
    return TextFormat("TRICK %d/13   %s   YOU %d", tricks + 1,
                      hearts_broken ? "HEARTS OPEN" : "HEARTS CLOSED", points[0]);
}
