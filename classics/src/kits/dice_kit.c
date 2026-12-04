#include "dice_kit.h"
#include <string.h>

static int dice[5], held[5], hand, rolls, total, scored;
static bool over, result;

static const char *cat_name[9] = {
    "HIGH CARD", "PAIR", "TWO PAIR", "THREE", "STRAIGHT", "FULL HOUSE", "FOUR", "FIVE", "NONE"
};
static const int cat_pts[9] = { 5, 10, 15, 20, 25, 30, 35, 50, 0 };

static void roll_dice(void) {
    for (int i = 0; i < 5; i++) if (!held[i]) dice[i] = 1 + (int)(core_rnd() % 6);
    c_sfx(SFX_LOCK);
}

void dice_kit_init(void) {
    hand = 1; total = 0; over = result = false; scored = 8;
    memset(held, 0, sizeof held);
    rolls = 1;
    roll_dice();
}

static int evaluate(void) {
    int c[7] = { 0 }, sum = 0, pairs = 0, triple = 0, four = 0, five = 0;
    for (int i = 0; i < 5; i++) { c[dice[i]]++; sum += dice[i]; }
    for (int i = 1; i <= 6; i++) {
        if (c[i] == 5) five = 1;
        if (c[i] == 4) four = 1;
        if (c[i] == 3) triple = 1;
        if (c[i] == 2) pairs++;
    }
    bool straight = false;
    for (int s = 1; s <= 2; s++) {
        bool ok = true;
        for (int i = 0; i < 5; i++) if (!c[s + i]) ok = false;
        if (ok) straight = true;
    }
    (void)sum;
    if (five) return 7;
    if (four) return 6;
    if (triple && pairs) return 5;
    if (straight) return 4;
    if (triple) return 3;
    if (pairs >= 2) return 2;
    if (pairs == 1) return 1;
    return 0;
}

static void score_hand(void) {
    scored = evaluate();
    total += cat_pts[scored];
    result = true;
    c_sfx(SFX_SCORE);
}

static void next_hand(void) {
    if (hand >= 5) { over = true; c_sfx(SFX_GAME_OVER); return; }
    hand++;
    memset(held, 0, sizeof held);
    rolls = 1;
    roll_dice();
    result = false;
    scored = 8;
}

void dice_kit_update(Input in, float dt) {
    (void)dt;
    if (over) {
        if (in.restart || in.confirm || in.action) dice_kit_init();
        return;
    }
    if (in.restart) { dice_kit_init(); return; }

    if (result) {
        if (in.confirm || in.action) next_hand();
        return;
    }

    if (in.one) { held[0] ^= 1; c_sfx(SFX_TICK); }
    if (in.two) { held[1] ^= 1; c_sfx(SFX_TICK); }
    if (in.three) { held[2] ^= 1; c_sfx(SFX_TICK); }
    if (in.four) { held[3] ^= 1; c_sfx(SFX_TICK); }
    if (in.five) { held[4] ^= 1; c_sfx(SFX_TICK); }

    if (in.mouse_left && in.mouse_gx >= 100 && in.mouse_gx < 380 &&
        in.mouse_gy >= 80 && in.mouse_gy < 140) {
        int i = (int)(in.mouse_gx - 100) / 56;
        if (i >= 0 && i < 5) { held[i] ^= 1; c_sfx(SFX_TICK); }
    }

    if (in.action || in.confirm) {
        if (rolls < 3) { roll_dice(); rolls++; }
        else score_hand();
    }
}

static void pip(float x, float y, int on) {
    if (on) c_circle(x, y, 4, P_PLUM); else c_circle(x, y, 4, (Color){ 61, 47, 66, 20 });
}

static void draw_die(float x, float y, int v, bool hold, int idx) {
    c_rect(x + 2, y + 3, 46, 46, (Color){ 61, 47, 66, 45 });
    c_rect(x, y, 46, 46, P_CREAM);
    c_rect_lines(x, y, 46, 46, hold ? 3 : 1, hold ? P_ROSE : P_PLUM2);
    int px = (int)x + 9, py = (int)y + 9;
    int a[9] = { 0 };
    if (v == 1) a[4] = 1;
    if (v == 2) { a[0] = 1; a[8] = 1; }
    if (v == 3) { a[0] = 1; a[4] = 1; a[8] = 1; }
    if (v == 4) { a[0] = 1; a[2] = 1; a[6] = 1; a[8] = 1; }
    if (v == 5) { a[0] = 1; a[2] = 1; a[4] = 1; a[6] = 1; a[8] = 1; }
    if (v == 6) { a[0] = 1; a[2] = 1; a[3] = 1; a[5] = 1; a[6] = 1; a[8] = 1; }
    for (int i = 0; i < 9; i++) pip(px + (i % 3) * 14, py + (i / 3) * 14, a[i]);
    if (hold) c_rect(x + 4, y + 4, 38, 3, P_ROSE);
    c_text_center_scale(TextFormat("%d", idx + 1), x + 23, y + 50, 1, P_PLUM2);
}

void dice_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_CREAM2);
    c_rect(0, 196, SCREEN_W, 74, P_LAVENDER);
    c_text_center("POKER DICE", SCREEN_W * 0.5f, 18, 24, P_PLUM);
    c_text_center(result ? cat_name[scored] : "1-5 HOLD   SPACE ROLL",
                  SCREEN_W * 0.5f, 46, 12, result ? P_ROSE : P_PLUM2);
    for (int i = 0; i < 5; i++) draw_die(100 + i * 56, 80, dice[i], held[i], i);

    if (result) {
        c_rect(120, 170, 240, 70, P_CREAM);
        c_rect_lines(120, 170, 240, 70, 3, P_PLUM);
        c_text_center(cat_name[scored], SCREEN_W * 0.5f, 180, 12, P_ROSE);
        c_text_center(TextFormat("+%d", cat_pts[scored]), SCREEN_W * 0.5f, 204, 24, P_PLUM);
        c_text_center("SPACE NEXT HAND", SCREEN_W * 0.5f, 230, 8, P_PLUM2);
    } else {
        c_text_center(TextFormat("ROLL %d / 3", rolls), SCREEN_W * 0.5f, 180, 12, P_PLUM);
        c_text_center("HOLD DICE   SPACE REROLL", SCREEN_W * 0.5f, 208, 8, P_PLUM2);
    }

    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 130, 82, 260, 106, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 130, 82, 260, 106, 3, P_PLUM);
        c_text_center("TABLE CLOSED", SCREEN_W * 0.5f, 98, 24, P_ROSE);
        c_text_center(TextFormat("TOTAL %d", total), SCREEN_W * 0.5f, 138, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 158, 8, P_PLUM2);
    }
}

const char *dice_kit_hud(void) {
    return TextFormat("HAND %d/5   ROLL %d/3   SCORE %d", hand, rolls, total);
}
