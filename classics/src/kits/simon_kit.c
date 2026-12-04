#include "simon_kit.h"
#include <string.h>

#define MAXSEQ 64
#define PADW 138
#define PADH 90
#define PADX0 102
#define PADY0 52
#define PADGAP 6

// phase: 0 playback, 1 input, 2 game over
static unsigned char seq[MAXSEQ];
static int len, playback_i, input_i, round_no, best, phase, show;
static float show_t, flash[4];

static int pad_at(float x, float y) {
    for (int i = 0; i < 4; i++) {
        float px = PADX0 + (i & 1) * (PADW + PADGAP);
        float py = PADY0 + (i >> 1) * (PADH + PADGAP);
        if (x >= px && x < px + PADW && y >= py && y < py + PADH) return i;
    }
    return -1;
}

static void start_round(void) {
    phase = 0;
    playback_i = 0;
    input_i = 0;
    show = -1;
    show_t = 0.45f;
    memset(flash, 0, sizeof flash);
}

void simon_kit_init(void) {
    len = 1;
    round_no = 1;
    seq[0] = (unsigned char)(core_rnd() % 4);
    start_round();
}

static void next_round(void) {
    if (round_no > best) best = round_no;
    round_no++;
    if (len < MAXSEQ) len++;
    seq[len - 1] = (unsigned char)(core_rnd() % 4);
    start_round();
}

static void pad_press(int p) {
    static const int sfx[4] = { SFX_TICK, SFX_COIN, SFX_MOVE, SFX_HIT };
    flash[p] = 0.22f;
    c_sfx(sfx[p]);
}

void simon_kit_update(Input in, float dt) {
    for (int i = 0; i < 4; i++) if (flash[i] > 0) flash[i] -= dt;

    if (phase == 2) {
        if (in.restart || in.confirm || in.action) simon_kit_init();
        return;
    }

    if (phase == 0) {
        show_t -= dt;
        if (show_t <= 0) {
            if (show >= 0) {
                show = -1;
                show_t = 0.12f;
            } else if (playback_i < len) {
                show = seq[playback_i++];
                pad_press(show);
                show_t = 0.38f;
            } else {
                phase = 1;
                input_i = 0;
            }
        }
        return;
    }

    int hit = -1;
    if (in.up_pressed) hit = 0;
    else if (in.right_pressed) hit = 1;
    else if (in.down_pressed) hit = 2;
    else if (in.left_pressed) hit = 3;
    else if (in.one) hit = 0;
    else if (in.two) hit = 1;
    else if (in.three) hit = 2;
    else if (in.four) hit = 3;
    else if (in.mouse_left) hit = pad_at(in.mouse_gx, in.mouse_gy);

    if (hit < 0) return;
    pad_press(hit);
    if (seq[input_i] == hit) {
        input_i++;
        if (input_i == len) next_round();
    } else {
        if (round_no - 1 > best) best = round_no - 1;
        phase = 2;
        c_sfx(SFX_GAME_OVER);
    }
}

static Color pad_color(int i) {
    switch (i) {
    case 0: return P_MINT;
    case 1: return P_PEACH;
    case 2: return P_BUTTER;
    default: return P_SKY;
    }
}

static void pad_symbol(int i, float cx, float cy, Color c) {
    if (i == 0) {
        DrawTriangle((Vector2){ cx, cy - 10 }, (Vector2){ cx + 12, cy + 8 },
                     (Vector2){ cx - 12, cy + 8 }, c);
    } else if (i == 1) {
        c_circle(cx, cy, 11, c);
    } else if (i == 2) {
        c_rect(cx - 10, cy - 10, 20, 20, c);
    } else {
        DrawPoly((Vector2){ cx, cy }, 4, 13, 45, c);
    }
}

void simon_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_CREAM2);
    c_rect(0, 226, SCREEN_W, SCREEN_H - 226, P_LAVENDER);
    c_rect(90, 36, 300, 210, P_CREAM);
    c_rect_lines(90, 36, 300, 210, 3, P_PLUM);

    const char *status = phase == 0 ? "WATCH" : phase == 1 ? "YOUR TURN" : "GAME OVER";
    c_text_center(status, SCREEN_W * 0.5f, 18, 12, phase == 2 ? P_ROSE : P_PLUM);

    for (int i = 0; i < 4; i++) {
        float px = PADX0 + (i & 1) * (PADW + PADGAP);
        float py = PADY0 + (i >> 1) * (PADH + PADGAP);
        bool lit = show == i || flash[i] > 0;
        Color c = pad_color(i);
        c_rect(px, py, PADW, PADH, c);
        if (lit) {
            c_rect(px + 3, py + 3, PADW - 6, PADH - 6, (Color){ 255, 248, 238, 80 });
            c_rect_lines(px + 3, py + 3, PADW - 6, PADH - 6, 3, P_CREAM);
        }
        c_rect_lines(px, py, PADW, PADH, 2, lit ? P_CREAM : P_PLUM);
        if (i == 0) pad_symbol(i, px + PADW * 0.5f, py + PADH * 0.5f, lit ? P_PLUM : P_CREAM);
        if (i == 1) pad_symbol(i, px + PADW * 0.5f, py + PADH * 0.5f, lit ? P_PLUM : P_CREAM);
        if (i == 2) pad_symbol(i, px + PADW * 0.5f, py + PADH * 0.5f, lit ? P_PLUM : P_CREAM);
        if (i == 3) pad_symbol(i, px + PADW * 0.5f, py + PADH * 0.5f, lit ? P_PLUM : P_CREAM);
    }

    if (phase == 2) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 130, 78, 260, 110, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 130, 78, 260, 110, 3, P_PLUM);
        c_text_center("SEQUENCE BROKEN", SCREEN_W * 0.5f, 96, 24, P_ROSE);
        c_text_center(TextFormat("ROUND %d", round_no - 1), SCREEN_W * 0.5f, 136, 12, P_PLUM);
        c_text_center("R TO TRY AGAIN", SCREEN_W * 0.5f, 156, 8, P_PLUM2);
    }
}

const char *simon_kit_hud(void) {
    return TextFormat("ROUND %d   BEST %d", round_no, best);
}
