#include "morris_kit.h"
#include <string.h>
#include <stdio.h>

#define CELL 26
#define OX 123
#define OY 18

static const int px[24] = { 2,5,8,8,8,5,2,2, 3,5,7,7,7,5,3,3, 4,5,6,6,6,5,4,4 };
static const int py[24] = { 2,2,2,5,8,8,8,5, 3,3,3,5,7,7,7,5, 4,4,4,5,6,6,6,5 };
static const int lines[16][3] = {
    {0,1,2},{2,3,4},{4,5,6},{6,7,0},
    {8,9,10},{10,11,12},{12,13,14},{14,15,8},
    {16,17,18},{18,19,20},{20,21,22},{22,23,16},
    {1,9,17},{3,11,19},{5,13,21},{7,15,23}
};
static int adj[24][4], nadj[24];
static unsigned char pt[24];
static int turn, hand[2], selected;
static float cpu_t;
static bool remove_mode, over, won, phase_move;
static float hint_t;
static char hint[24];

static void build_adj(void) {
    memset(nadj, 0, sizeof nadj);
    for (int i = 0; i < 3; i++) {
        int base = i * 8;
        for (int k = 0; k < 8; k++) {
            int a = base + k, b = base + (k + 1) % 8;
            adj[a][nadj[a]++] = b; adj[b][nadj[b]++] = a;
        }
    }
    int spokes[4][3] = { {1,9,17},{3,11,19},{5,13,21},{7,15,23} };
    for (int s = 0; s < 4; s++) for (int k = 0; k < 2; k++) {
        int a = spokes[s][k], b = spokes[s][k + 1];
        adj[a][nadj[a]++] = b; adj[b][nadj[b]++] = a;
    }
}

static bool mill(int p, int who) {
    for (int i = 0; i < 16; i++) if (lines[i][0] == p || lines[i][1] == p || lines[i][2] == p) {
        if (pt[lines[i][0]] == who && pt[lines[i][1]] == who && pt[lines[i][2]] == who) return true;
    }
    return false;
}

static int count_pieces(int who) {
    int n = 0;
    for (int i = 0; i < 24; i++) if (pt[i] == who) n++;
    return n;
}

void morris_kit_init(void) {
    build_adj();
    memset(pt, 0, sizeof pt);
    hand[0] = hand[1] = 9;
    turn = 1; selected = -1; cpu_t = 0; remove_mode = over = won = false;
    phase_move = false; hint_t = 0; hint[0] = 0;
}

static void end_turn(void) {
    turn = 3 - turn;
    selected = -1;
    if (hand[0] == 0 && hand[1] == 0) phase_move = true;
    if (phase_move) {
        int n = count_pieces(turn);
        if (n < 3) { over = true; won = turn == 2; c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER); return; }
        if (n > 3) {
            bool any = false;
            for (int i = 0; i < 24; i++) if (pt[i] == turn) for (int k = 0; k < nadj[i]; k++)
                if (!pt[adj[i][k]]) any = true;
            if (!any) { over = true; won = turn == 2; c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER); return; }
        }
    }
    if (turn == 2 && !core_two_player()) cpu_t = 0.55f;
}

static void place(int i) {
    pt[i] = (unsigned char)turn;
    hand[turn - 1]--;
    c_sfx(SFX_MOVE);
    if (mill(i, turn)) { remove_mode = true; c_sfx(SFX_SCORE); }
    else end_turn();
}

static bool can_remove(int i, int opp) {
    if (pt[i] != opp) return false;
    if (!mill(i, opp)) return true;
    for (int k = 0; k < 24; k++)
        if (pt[k] == opp && !mill(k, opp)) return false;
    return true;
}

static void remove_piece(int i) {
    if (pt[i] != 3 - turn) { c_sfx(SFX_ERROR); return; }
    if (!can_remove(i, 3 - turn)) {
        snprintf(hint, sizeof hint, "PROTECTED");
        hint_t = 1.4f;
        c_sfx(SFX_ERROR);
        return;
    }
    pt[i] = 0;
    c_sfx(SFX_HIT);
    remove_mode = false;
    if (count_pieces(3 - turn) < 3) { over = true; won = turn == 1; c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER); return; }
    end_turn();
}

static void move_piece(int to) {
    if (selected < 0 || pt[to]) return;
    bool ok = count_pieces(turn) == 3;
    if (!ok) for (int k = 0; k < nadj[selected]; k++) if (adj[selected][k] == to) ok = true;
    if (!ok) { c_sfx(SFX_ERROR); return; }
    pt[to] = pt[selected]; pt[selected] = 0;
    c_sfx(SFX_MOVE);
    int from = selected; selected = -1;
    if (mill(to, turn)) { remove_mode = true; c_sfx(SFX_SCORE); }
    else end_turn();
    (void)from;
}

static void cpu_move(void) {
    if (remove_mode) {
        for (int i = 0; i < 24; i++) if (can_remove(i, 1)) { remove_piece(i); return; }
        return;
    }
    if (phase_move) {
        bool fly = count_pieces(2) == 3;
        for (int i = 0; i < 24; i++) if (pt[i] == 2) {
            if (fly) {
                for (int to = 0; to < 24; to++) if (!pt[to]) {
                    selected = i; move_piece(to); return;
                }
            } else for (int k = 0; k < nadj[i]; k++) {
                int to = adj[i][k];
                if (!pt[to]) { selected = i; move_piece(to); return; }
            }
        }
        end_turn(); return;
    }
    for (int i = 0; i < 24; i++) if (!pt[i]) { place(i); return; }
}

void morris_kit_update(Input in, float dt) {
    if (hint_t > 0) hint_t -= dt;
    if (over) {
        if (in.restart || in.confirm || in.mouse_left) morris_kit_init();
        return;
    }
    if (in.restart) { morris_kit_init(); return; }
    if (turn == 2 && !core_two_player()) {
        cpu_t -= dt;
        if (cpu_t <= 0) cpu_move();
        return;
    }
    if (!in.mouse_left || in.mouse_gx < OX || in.mouse_gx >= OX + 9 * CELL ||
        in.mouse_gy < OY || in.mouse_gy >= OY + 9 * CELL) return;
    int gx = (int)(in.mouse_gx - OX) / CELL, gy = (int)(in.mouse_gy - OY) / CELL;
    int hit = -1;
    for (int i = 0; i < 24; i++) if (px[i] == gx && py[i] == gy) hit = i;
    if (hit < 0) return;
    if (remove_mode) remove_piece(hit);
    else if (!pt[hit]) {
        if (phase_move) move_piece(hit);
        else place(hit);
    } else if (pt[hit] == turn) {
        selected = hit;
        c_sfx(SFX_TICK);
    }
}

void morris_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(OX - 8, OY - 8, 9 * CELL + 16, 9 * CELL + 16, P_CREAM);
    c_rect_lines(OX - 8, OY - 8, 9 * CELL + 16, 9 * CELL + 16, 2, P_PLUM);
    for (int i = 0; i < 3; i++) {
        int b = i * 8;
        for (int k = 0; k < 8; k++) {
            int a = b + k, c = b + (k + 1) % 8;
            c_line(OX + px[a] * CELL + CELL * 0.5f, OY + py[a] * CELL + CELL * 0.5f,
                   OX + px[c] * CELL + CELL * 0.5f, OY + py[c] * CELL + CELL * 0.5f, P_PLUM2);
        }
    }
    int sp[4][3] = { {1,9,17},{3,11,19},{5,13,21},{7,15,23} };
    for (int s = 0; s < 4; s++) for (int k = 0; k < 2; k++)
        c_line(OX + px[sp[s][k]] * CELL + CELL * 0.5f, OY + py[sp[s][k]] * CELL + CELL * 0.5f,
               OX + px[sp[s][k + 1]] * CELL + CELL * 0.5f, OY + py[sp[s][k + 1]] * CELL + CELL * 0.5f, P_PLUM2);
    for (int i = 0; i < 24; i++) {
        float x = OX + px[i] * CELL + CELL * 0.5f, y = OY + py[i] * CELL + CELL * 0.5f;
        c_circle(x, y, 10, P_CREAM2);
        if (pt[i]) c_circle(x, y, 8, pt[i] == 1 ? P_ROSE : P_SKY);
        if (remove_mode && can_remove(i, 3 - turn)) {
            c_rect_lines(x - 14, y - 14, 28, 28, 2, P_BUTTER);
            c_rect_lines(x - 17, y - 17, 34, 34, 1, P_ROSE);
        }
        if (selected == i) c_rect_lines(x - 12, y - 12, 24, 24, 2, P_MINT);
    }
    c_text_scale(core_two_player() ? "2P" : "VS CPU", 18, 120, 1, P_PLUM2);
    if (remove_mode) {
        c_text_scale(turn == 1 ? "P1 MILL" : "P2 MILL", 18, 142, 1, P_ROSE);
        c_text_scale("TAKE SKY", 18, 158, 1, P_SKY);
    } else {
        c_text_center(turn == 1 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU",
                      60, 160, 8, P_PLUM2);
    }
    if (hint_t > 0) c_text_scale(hint, 18, 176, 1, P_ROSE);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 84, 240, 100, P_CREAM);
        c_rect_lines(120, 84, 240, 100, 3, P_PLUM);
        c_text_center(won ? "P1 WINS" : "P2 WINS", 240, 100, 24, won ? P_SAGE : P_SKY);
        c_text_center("R OR CLICK TO PLAY AGAIN", 240, 150, 8, P_PLUM2);
    }
}

const char *morris_kit_hud(void) {
    return TextFormat("P1 %d   P2 %d   %s", hand[0] + count_pieces(1), hand[1] + count_pieces(2),
                      over ? "DONE" : turn == 1 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU");
}
