#include "pyramid_kit.h"
#include "card_kit.h"
#include <string.h>

static int pyr[7][7], stock[24], waste[24];
static int stock_n, waste_n, left;
static int sel_r, sel_c;
static bool sel_waste, redealt, over, won;
static float msg_t;
static float hover_x = -1, hover_y = -1;

static int rank(int id) { return id % 13 + 1; }

static bool visible(int r, int c) {
    if (pyr[r][c] < 0) return false;
    if (r == 6) return true;
    return pyr[r + 1][c] < 0 && pyr[r + 1][c + 1] < 0;
}

static void remove_pyr(int r, int c) {
    pyr[r][c] = -1;
    left--;
    c_sfx(SFX_COIN);
}

static void remove_waste(void) {
    waste_n--;
    c_sfx(SFX_COIN);
}

static void check_win(void) {
    if (left <= 0) { over = won = true; c_sfx(SFX_LEVEL); }
}

void pyramid_kit_init(void) {
    int deck[52];
    for (int i = 0; i < 52; i++) deck[i] = i;
    card_shuffle(deck, 52);
    int k = 0;
    for (int r = 0; r < 7; r++) for (int c = 0; c <= r; c++) pyr[r][c] = deck[k++];
    stock_n = 24;
    for (int i = 0; i < 24; i++) stock[i] = deck[28 + i];
    waste_n = 0;
    left = 28;
    sel_r = sel_c = -1;
    sel_waste = false;
    redealt = over = won = false;
    msg_t = 0;
    hover_x = hover_y = -1;
}

static void select_pyr(int r, int c) {
    if (!visible(r, c)) { c_sfx(SFX_ERROR); return; }
    int id = pyr[r][c];
    if (sel_waste) {
        if (rank(id) + rank(waste[waste_n - 1]) == 13) {
            remove_pyr(r, c);
            remove_waste();
            check_win();
        } else { msg_t = 1.0f; c_sfx(SFX_ERROR); }
        sel_waste = false;
        return;
    }
    if (sel_r >= 0) {
        if (sel_r == r && sel_c == c) { sel_r = sel_c = -1; return; }
        if (rank(id) + rank(pyr[sel_r][sel_c]) == 13) {
            remove_pyr(r, c);
            remove_pyr(sel_r, sel_c);
            sel_r = sel_c = -1;
            check_win();
            return;
        }
        c_sfx(SFX_ERROR);
    }
    if (rank(id) == 13) { remove_pyr(r, c); sel_r = sel_c = -1; check_win(); return; }
    sel_r = r; sel_c = c;
    sel_waste = false;
    c_sfx(SFX_TICK);
}

static void select_waste(void) {
    if (waste_n <= 0) { c_sfx(SFX_ERROR); return; }
    if (sel_waste) { sel_waste = false; return; }
    if (sel_r >= 0) {
        if (rank(waste[waste_n - 1]) + rank(pyr[sel_r][sel_c]) == 13) {
            remove_pyr(sel_r, sel_c);
            remove_waste();
            sel_r = sel_c = -1;
            check_win();
        } else { msg_t = 1.0f; c_sfx(SFX_ERROR); }
        return;
    }
    if (rank(waste[waste_n - 1]) == 13) { remove_waste(); check_win(); return; }
    sel_waste = true;
    c_sfx(SFX_TICK);
}

static void draw_stock(void) {
    if (stock_n > 0) card_draw(390, 200, 32, 44, 0, false);
    else {
        c_rect(390, 200, 32, 44, P_CREAM2);
        c_rect_lines(390, 200, 32, 44, 1, P_PLUM2);
        c_text_center("R", 406, 218, 8, P_ROSE);
    }
    c_text_center(TextFormat("%d", stock_n), 406, 248, 8, P_PLUM2);
    if (waste_n > 0) {
        card_draw(430, 200, 32, 44, waste[waste_n - 1], true);
        if (sel_waste) c_rect_lines(428, 198, 36, 48, 2, P_MINT);
    } else c_rect(430, 200, 32, 44, (Color){ 61, 47, 66, 30 });
}

void pyramid_kit_update(Input in, float dt) {
    if (msg_t > 0) msg_t -= dt;
    if (over) {
        if (in.restart || in.confirm) pyramid_kit_init();
        return;
    }
    if (in.restart) { pyramid_kit_init(); return; }
    hover_x = in.mouse_gx; hover_y = in.mouse_gy;
    if (!in.mouse_left) return;

    if (hover_x >= 390 && hover_x < 422 && hover_y >= 200 && hover_y < 244) {
        if (stock_n > 0) {
            waste[waste_n++] = stock[--stock_n];
            c_sfx(SFX_TICK);
        } else if (waste_n > 0 && !redealt) {
            while (waste_n > 0) stock[stock_n++] = waste[--waste_n];
            redealt = true;
            c_sfx(SFX_LEVEL);
        } else c_sfx(SFX_ERROR);
        return;
    }
    if (hover_x >= 430 && hover_x < 462 && hover_y >= 200 && hover_y < 244) {
        select_waste();
        return;
    }

    for (int r = 6; r >= 0; r--) for (int c = 0; c <= r; c++) {
        float x = 240 - 16 * (r + 1) + c * 32;
        float y = 10 + r * 22;
        if (hover_x >= x && hover_x < x + 32 && hover_y >= y && hover_y < y + 44) {
            if (pyr[r][c] >= 0) select_pyr(r, c);
            return;
        }
    }
}

void pyramid_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_SAGE);
    for (int r = 0; r < 7; r++) for (int c = 0; c <= r; c++) {
        int id = pyr[r][c];
        if (id < 0) continue;
        float x = 240 - 16 * (r + 1) + c * 32;
        float y = 10 + r * 22;
        bool vis = visible(r, c);
        card_draw(x, y, 32, 44, id, vis);
        if (sel_r == r && sel_c == c) c_rect_lines(x - 2, y - 2, 36, 48, 2, P_MINT);
    }
    draw_stock();
    c_text_scale("PAIR TO 13", 20, 18, 2, P_PLUM);
    c_text_scale("K REMOVES", 20, 42, 1, P_PLUM2);
    c_text_scale("DRAW", 390, 188, 1, P_PLUM2);
    c_text_scale("WASTE", 430, 188, 1, P_PLUM2);
    if (msg_t > 0) c_text_center("NO MATCH", 240, 160, 12, P_ROSE);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 130, 84, 260, 100, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 130, 84, 260, 100, 3, P_PLUM);
        c_text_center("PYRAMID CLEAR", SCREEN_W * 0.5f, 100, 24, P_SAGE);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 148, 8, P_PLUM2);
    }
}

const char *pyramid_kit_hud(void) {
    return TextFormat("CARDS %d   STOCK %d   %s", left, stock_n, over ? "CLEAR" : "PAIR 13");
}
