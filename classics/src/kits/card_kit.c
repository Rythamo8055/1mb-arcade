#include "card_kit.h"

static const char *rank_text(int r) {
    static const char *t[13] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K" };
    return t[r];
}

Color card_ink(int id) {
    int s = id / 13;
    return (s == 1 || s == 2) ? P_ROSE : P_PLUM;
}

void card_shuffle(int *deck, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = (int)(core_rnd() % (unsigned)(i + 1));
        int t = deck[i]; deck[i] = deck[j]; deck[j] = t;
    }
}

void card_sort(int *hand, int n) {
    for (int i = 1; i < n; i++) {
        int v = hand[i], j = i - 1;
        while (j >= 0 && (hand[j] / 13 > v / 13 || (hand[j] / 13 == v / 13 && hand[j] % 13 > v % 13))) {
            hand[j + 1] = hand[j]; j--;
        }
        hand[j + 1] = v;
    }
}

static void suit_icon(float cx, float cy, float r, int suit, Color c) {
    if (suit == 1) {
        c_circle(cx - r * 0.42f, cy - r * 0.25f, r * 0.5f, c);
        c_circle(cx + r * 0.42f, cy - r * 0.25f, r * 0.5f, c);
        DrawTriangle((Vector2){ cx - r * 0.9f, cy }, (Vector2){ cx + r * 0.9f, cy },
                     (Vector2){ cx, cy + r }, c);
    } else if (suit == 2) {
        DrawPoly((Vector2){ cx, cy }, 4, r, 45, c);
    } else if (suit == 3) {
        c_circle(cx, cy - r * 0.45f, r * 0.42f, c);
        c_circle(cx - r * 0.45f, cy + r * 0.2f, r * 0.42f, c);
        c_circle(cx + r * 0.45f, cy + r * 0.2f, r * 0.42f, c);
        c_rect(cx - r * 0.14f, cy + r * 0.25f, r * 0.28f, r * 0.75f, c);
    } else {
        DrawTriangle((Vector2){ cx, cy - r }, (Vector2){ cx + r * 0.9f, cy + r * 0.1f },
                     (Vector2){ cx - r * 0.9f, cy + r * 0.1f }, c);
        c_circle(cx - r * 0.42f, cy + r * 0.05f, r * 0.36f, c);
        c_circle(cx + r * 0.42f, cy + r * 0.05f, r * 0.36f, c);
        c_rect(cx - r * 0.12f, cy + r * 0.15f, r * 0.24f, r * 0.75f, c);
    }
}

void card_draw(float x, float y, float w, float h, int id, bool up) {
    c_rect(x + 2, y + 2, w, h, (Color){ 61, 47, 66, 45 });
    c_rect(x, y, w, h, P_CREAM);
    c_rect_lines(x, y, w, h, 1, P_PLUM2);
    if (!up) {
        c_rect(x + 3, y + 3, w - 6, h - 6, P_PLUM);
        c_rect_lines(x + 4, y + 4, w - 8, h - 8, 1, (Color){ 190, 174, 221, 120 });
        for (float yy = 7; yy < h - 6; yy += 7)
            for (float xx = 7; xx < w - 6; xx += 7)
                c_rect(x + xx, y + yy, 2, 2, (Color){ 245, 226, 160, 95 });
        c_rect(x + w * 0.5f - 1, y + h * 0.5f - 1, 3, 3, P_CREAM);
        return;
    }
    int suit = id / 13, r = id % 13;
    Color ink = card_ink(id);
    int sc = w >= 34 ? 2 : 1;
    c_text_scale(rank_text(r), x + 3, y + 1, sc, ink);
    if (r >= 9) c_text_scale(rank_text(r), x + w - 3 - c_text_width(rank_text(r), sc),
                             y + h - 8 * sc - 2, sc, ink);
    suit_icon(x + w * 0.5f, y + h * (r >= 9 ? 0.52f : 0.58f), w * 0.20f, suit, ink);
}
