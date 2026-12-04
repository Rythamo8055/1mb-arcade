#include "memory_kit.h"
#include "card_kit.h"
#include <string.h>

#define N 16
#define CW 46
#define CH 54
#define GAP 5
#define OX 138
#define OY 14

static int ids[N], up[N], matched[N], first, second, turn, score[2];
static float cpu_t;
static float wait_t;
static bool over;

void memory_kit_init(void) {
    // Eight ranks in two suits: matching is by rank, as in Concentration.
    for (int i = 0; i < 8; i++) { ids[i * 2] = i; ids[i * 2 + 1] = i + 13; }
    for (int i = N - 1; i > 0; i--) {
        int j = (int)(core_rnd() % (unsigned)(i + 1));
        int t = ids[i]; ids[i] = ids[j]; ids[j] = t;
    }
    memset(up, 0, sizeof up); memset(matched, 0, sizeof matched);
    first = second = -1; turn = 1; score[0] = score[1] = 0;
    wait_t = 0; cpu_t = 0; over = false;
}

static int card_at(float mx, float my) {
    if (mx < OX || mx >= OX + 4 * (CW + GAP) || my < OY || my >= OY + 4 * (CH + GAP)) return -1;
    int x = (int)(mx - OX) / (CW + GAP), y = (int)(my - OY) / (CH + GAP);
    return y * 4 + x;
}

static void flip(int i) {
    if (i < 0 || i >= N || matched[i] || up[i] || wait_t > 0) return;
    up[i] = 1;
    c_sfx(SFX_TICK);
    if (first < 0) { first = i; return; }
    second = i;
    wait_t = 0.68f;
}

static void choose_cpu(void) {
    int avail[N], n = 0;
    for (int i = 0; i < N; i++) if (!matched[i] && !up[i] && i != first) avail[n++] = i;
    if (n) flip(avail[core_rnd() % n]);
}

void memory_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) memory_kit_init();
        return;
    }
    if (in.restart) { memory_kit_init(); return; }
    if (wait_t > 0) {
        wait_t -= dt;
        if (wait_t <= 0) {
            if (ids[first] % 13 == ids[second] % 13) {
                matched[first] = matched[second] = 1;
                score[turn - 1]++;
                c_sfx(SFX_SCORE);
                first = second = -1;
                bool all = true;
                for (int i = 0; i < N; i++) if (!matched[i]) all = false;
                if (all) { over = true; c_sfx(SFX_LEVEL); }
            } else {
                up[first] = up[second] = 0;
                first = second = -1;
                turn = 3 - turn;
                c_sfx(SFX_ERROR);
            }
        }
        return;
    }

    if (turn == 2 && !core_two_player()) {
        cpu_t -= dt;
        if (cpu_t <= 0) {
            if (first < 0) { choose_cpu(); cpu_t = 0.42f; }
            else choose_cpu();
        }
        return;
    }

    if (in.mouse_left) {
        int i = card_at(in.mouse_gx, in.mouse_gy);
        if (i >= 0) flip(i);
    }
}

void memory_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_text_scale("MEMORY", 18, 70, 1, P_PLUM);
    c_text_scale("MATCH", 18, 82, 1, P_ROSE);
    c_text_scale(TextFormat("P1 %d", score[0]), 18, 110, 1, P_ROSE);
    c_text_scale(TextFormat("P2 %d", score[1]), 18, 126, 1, P_SKY);
    c_text_scale(core_two_player() ? "2P" : "CPU", 18, 142, 1, P_PLUM2);
    for (int i = 0; i < N; i++) {
        float x = OX + (i % 4) * (CW + GAP);
        float y = OY + (i / 4) * (CH + GAP);
        if (matched[i]) {
            c_rect(x, y, CW, CH, P_CREAM2);
            c_rect_lines(x, y, CW, CH, 1, P_MINT);
        } else card_draw(x, y, CW, CH, ids[i], up[i]);
    }
    bool tie = score[0] == score[1];
    c_text_center(over ? (tie ? "DRAW" : score[0] > score[1] ? "P1 WINS" : "P2 WINS") :
                  (turn == 1 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU"),
                  240, 252, 8, P_PLUM2);
    if (over) {
        c_rect(120, 86, 240, 96, P_CREAM);
        c_rect_lines(120, 86, 240, 96, 3, P_PLUM);
        c_text_center(tie ? "DRAW" : score[0] > score[1] ? "P1 WINS" : "P2 WINS",
                      240, 102, 24, P_SAGE);
        c_text_center(TextFormat("%d - %d", score[0], score[1]), 240, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", 240, 158, 8, P_PLUM2);
    }
}

const char *memory_kit_hud(void) {
    return TextFormat("P1 %d   P2 %d   %s", score[0], score[1],
                      over ? "DONE" : turn == 1 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU");
}
