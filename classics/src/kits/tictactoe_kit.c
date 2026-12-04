#include "tictactoe_kit.h"

static unsigned char bd[9];
static int turn;
static float cpu_t;
static bool over, won;

static const int lines[8][3] = {
    { 0,1,2 }, { 3,4,5 }, { 6,7,8 }, { 0,3,6 },
    { 1,4,7 }, { 2,5,8 }, { 0,4,8 }, { 2,4,6 }
};

static int winner(void) {
    for (int i = 0; i < 8; i++) if (bd[lines[i][0]] && bd[lines[i][0]] == bd[lines[i][1]] &&
                               bd[lines[i][0]] == bd[lines[i][2]]) return bd[lines[i][0]];
    return 0;
}

static bool full(void) { for (int i = 0; i < 9; i++) if (!bd[i]) return false; return true; }

void tictactoe_kit_init(void) {
    for (int i = 0; i < 9; i++) bd[i] = 0;
    turn = 1; cpu_t = 0; over = won = false;
}

static void place(int i) {
    if (i < 0 || i > 8 || bd[i] || over) return;
    bd[i] = (unsigned char)turn;
    c_sfx(SFX_MOVE);
    int w = winner();
    if (w) { over = true; won = w == 1; c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER); return; }
    if (full()) { over = true; c_sfx(SFX_GAME_OVER); return; }
    turn = 3 - turn;
    if (turn == 2 && !core_two_player()) cpu_t = 0.5f;
}

static int cpu_pick(void) {
    for (int p = 2; p >= 1; p--) for (int i = 0; i < 9; i++) {
        if (bd[i]) continue;
        bd[i] = (unsigned char)p;
        int w = winner();
        bd[i] = 0;
        if (w) return i;
    }
    if (!bd[4]) return 4;
    int c[4] = { 0, 2, 6, 8 };
    for (int i = 0; i < 4; i++) if (!bd[c[i]]) return c[i];
    for (int i = 0; i < 9; i++) if (!bd[i]) return i;
    return 0;
}

void tictactoe_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) tictactoe_kit_init();
        return;
    }
    if (in.restart) { tictactoe_kit_init(); return; }
    if (turn == 2 && !core_two_player()) {
        cpu_t -= dt;
        if (cpu_t > 0) return;
        place(cpu_pick());
        return;
    }
    if (in.mouse_left && in.mouse_gx >= 162 && in.mouse_gx < 318 &&
        in.mouse_gy >= 55 && in.mouse_gy < 211) {
        int x = (int)(in.mouse_gx - 162) / 52;
        int y = (int)(in.mouse_gy - 55) / 52;
        place(y * 3 + x);
    }
}

void tictactoe_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(155, 48, 170, 170, P_CREAM);
    c_rect_lines(155, 48, 170, 170, 3, P_PLUM);
    for (int i = 1; i < 3; i++) {
        c_rect(162 + i * 52 - 1, 55, 2, 156, P_PLUM2);
        c_rect(162, 55 + i * 52 - 1, 156, 2, P_PLUM2);
    }
    for (int i = 0; i < 9; i++) {
        float cx = 162 + (i % 3) * 52 + 26;
        float cy = 55 + (i / 3) * 52 + 26;
        if (bd[i] == 1) {
            c_line(cx - 14, cy - 14, cx + 14, cy + 14, P_ROSE);
            c_line(cx + 14, cy - 14, cx - 14, cy + 14, P_ROSE);
        } else if (bd[i] == 2) {
            c_circle(cx, cy, 14, P_SKY);
            c_circle(cx, cy, 10, P_LAVENDER);
        }
    }
    c_text_center_scale("P1", 78, 92, 2, P_ROSE);
    c_line(60, 120, 96, 156, P_ROSE);
    c_line(96, 120, 60, 156, P_ROSE);
    c_text_center_scale("P2", 402, 92, 2, P_SKY);
    c_circle(402, 138, 18, P_SKY);
    c_circle(402, 138, 12, P_LAVENDER);
    c_text_center(over ? (won ? "P1 WINS" : (full() ? "DRAW" : "P2 WINS")) :
                  (turn == 1 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU"),
                  240, 24, 12, P_PLUM);
    if (over) {
        c_rect(120, 92, 240, 84, P_CREAM);
        c_rect_lines(120, 92, 240, 84, 3, P_PLUM);
        c_text_center(won ? "P1 WINS" : full() ? "DRAW" : "P2 WINS", 240, 106, 24,
                      won ? P_SAGE : P_ROSE);
        c_text_center("R OR ENTER TO PLAY AGAIN", 240, 150, 8, P_PLUM2);
    }
}

const char *tictactoe_kit_hud(void) {
    if (over) return won ? "P1 WINS" : full() ? "DRAW" : "P2 WINS";
    return TextFormat("%s", turn == 1 ? "P1 TURN" : core_two_player() ? "P2 TURN" : "CPU");
}
