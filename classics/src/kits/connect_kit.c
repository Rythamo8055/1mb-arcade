#include "connect_kit.h"
#include <string.h>

#define CW 7
#define CH 6
#define CELL 32
#define OX 128
#define OY 39

static unsigned char bd[CW][CH];
static int turn, cpu_t;
static int col[2] = { 3, 3 };
static float hover_x = -1, hover_y = -1;
static bool over, won;

static int drop_row(int x) {
    for (int y = CH - 1; y >= 0; y--) if (!bd[x][y]) return y;
    return -1;
}

static bool check4(int x, int y, int who) {
    static const int dx[4] = { 1, 0, 1, 1 };
    static const int dy[4] = { 0, 1, 1, -1 };
    for (int d = 0; d < 4; d++) {
        int n = 1;
        for (int s = -1; s <= 1; s += 2) {
            int nx = x + dx[d] * s, ny = y + dy[d] * s;
            while (nx >= 0 && nx < CW && ny >= 0 && ny < CH && bd[nx][ny] == who) {
                n++; nx += dx[d] * s; ny += dy[d] * s;
            }
        }
        if (n >= 4) return true;
    }
    return false;
}

static bool full(void) {
    for (int x = 0; x < CW; x++) if (!bd[x][0]) return false;
    return true;
}

static void finish_drop(int x, int y, int who) {
    if (check4(x, y, who)) {
        over = true; won = who == 1;
        c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
    } else if (full()) {
        over = true; won = false;
        c_sfx(SFX_GAME_OVER);
    } else {
        turn = 3 - turn;
        if (turn == 2 && !core_two_player()) cpu_t = 0.55f;
    }
}

static int play(int x, int who, bool sound) {
    if (x < 0 || x >= CW) return -1;
    int y = drop_row(x);
    if (y < 0) return -1;
    bd[x][y] = (unsigned char)who;
    if (sound) c_sfx(SFX_MOVE);
    return y;
}

void connect_kit_init(void) {
    memset(bd, 0, sizeof bd);
    turn = 1; cpu_t = 0; over = won = false;
    col[0] = col[1] = 3;
}

void connect_kit_update(Input in, float dt) {
    if (over) {
        if (in.restart || in.confirm) connect_kit_init();
        return;
    }
    if (in.restart) { connect_kit_init(); return; }
    hover_x = in.mouse_gx; hover_y = in.mouse_gy;

    if (core_two_player()) {
        Input pi = turn == 1 ? in : core_p2_input();
        int side = turn - 1;
        if (pi.left_pressed) col[side] = (col[side] + CW - 1) % CW;
        if (pi.right_pressed) col[side] = (col[side] + 1) % CW;
        if (pi.action || pi.confirm) {
            int y = play(col[side], turn, true);
            if (y >= 0) finish_drop(col[side], y, turn);
            else c_sfx(SFX_ERROR);
        }
        return;
    }

    if (turn == 2) {
        cpu_t -= dt;
        if (cpu_t > 0) return;
        int best = -1;
        for (int x = 0; x < CW; x++) if (drop_row(x) >= 0) {
            int y = drop_row(x);
            bd[x][y] = 2;
            bool w = check4(x, y, 2);
            bd[x][y] = 0;
            if (w) { best = x; break; }
        }
        if (best < 0) for (int x = 0; x < CW; x++) if (drop_row(x) >= 0) {
            int y = drop_row(x);
            bd[x][y] = 1;
            bool w = check4(x, y, 1);
            bd[x][y] = 0;
            if (w) { best = x; break; }
        }
        if (best < 0) {
            int order[7] = { 3, 2, 4, 1, 5, 0, 6 };
            for (int i = 0; i < 7; i++) if (drop_row(order[i]) >= 0) { best = order[i]; break; }
        }
        int y = play(best, 2, true);
        if (y >= 0) finish_drop(best, y, 2);
        return;
    }

    if (in.mouse_left && in.mouse_gx >= OX && in.mouse_gx < OX + CW * CELL &&
        in.mouse_gy >= OY && in.mouse_gy < OY + CH * CELL) {
        int x = (int)(in.mouse_gx - OX) / CELL;
        int y = play(x, 1, true);
        if (y >= 0) finish_drop(x, y, 1);
        else c_sfx(SFX_ERROR);
    }
}

void connect_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(OX - 8, OY - 8, CW * CELL + 16, CH * CELL + 16, P_SKY);
    c_rect_lines(OX - 8, OY - 8, CW * CELL + 16, CH * CELL + 16, 3, P_PLUM);
    for (int x = 0; x < CW; x++) for (int y = 0; y < CH; y++) {
        float cx = OX + x * CELL + CELL * 0.5f;
        float cy = OY + y * CELL + CELL * 0.5f;
        c_circle(cx, cy, 12, P_CREAM2);
        c_circle(cx, cy, 10, P_LAVENDER);
        if (bd[x][y] == 1) {
            c_circle(cx, cy, 10, P_ROSE);
            c_circle(cx - 3, cy - 3, 3, (Color){ 255, 248, 238, 110 });
        } else if (bd[x][y] == 2) {
            c_circle(cx, cy, 10, P_CREAM);
            c_circle(cx - 3, cy - 3, 3, P_CREAM2);
        }
    }
    if (core_two_player() && !over) {
        int x = col[turn - 1];
        if (drop_row(x) >= 0) {
            float cx = OX + x * CELL;
            c_rect_lines(cx + 2, OY - 6, CELL - 4, CH * CELL + 2, 2,
                         turn == 1 ? P_ROSE : P_MINT);
        }
    } else if (turn == 1 && !over && hover_x >= OX && hover_x < OX + CW * CELL &&
        hover_y >= OY && hover_y < OY + CH * CELL) {
        int x = (int)(hover_x - OX) / CELL;
        if (x >= 0 && x < CW && drop_row(x) >= 0) {
            float cx = OX + x * CELL;
            c_rect_lines(cx + 2, OY - 6, CELL - 4, CH * CELL + 2, 2, P_MINT);
        }
    }
    c_text_center(core_two_player() ? (turn == 1 ? "P1 TURN" : "P2 TURN") :
                      (turn == 1 ? "YOUR TURN" : "CPU"), SCREEN_W * 0.5f, 8, 12, P_PLUM);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(SCREEN_W * 0.5f - 124, 88, 248, 92, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 124, 88, 248, 92, 3, P_PLUM);
        c_text_center(won ? (core_two_player() ? "P1 WINS" : "FOUR IN A ROW") :
                      (core_two_player() ? "P2 WINS" : "CPU WINS"), SCREEN_W * 0.5f, 104, 24,
                      won ? P_SAGE : P_ROSE);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 148, 8, P_PLUM2);
    }
}

const char *connect_kit_hud(void) {
    if (core_two_player()) return TextFormat("%s", turn == 1 ? "P1 TURN" : "P2 TURN");
    return TextFormat("%s", over ? (won ? "YOU WIN" : "CPU WINS") :
                      turn == 1 ? "YOUR TURN" : "CPU");
}
