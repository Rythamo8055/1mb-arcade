#include "sokoban_kit.h"
#include <string.h>

#define BW 8
#define BH 8
#define CELL 28
#define OX ((SCREEN_W - BW * CELL) / 2)
#define OY 30
#define MAX_UNDO 512

static const char *levels[] = {
    "########" "#      #" "#  .   #" "#  $   #" "#  @   #" "#      #" "#      #" "########",
    "########" "#      #" "# .  . #" "# $  $ #" "#  @   #" "#      #" "#      #" "########",
    "########" "#      #" "# .    #" "# $    #" "#  @   #" "#   $  #" "#    . #" "########",
    "########" "#  #   #" "#  # . #" "#    $ #" "#  @   #" "# .$   #" "#      #" "########",
    "########" "#   #  #" "# . #  #" "# $ #  #" "#  @   #" "#   $ .#" "#      #" "########",
    "########" "# .  . #" "# $  $ #" "#  @   #" "#      #" "# $  $ #" "# .  . #" "########",
    "########" "#  #   #" "#  # . #" "#  $   #" "#  @ $ #" "# .  # #" "#      #" "########",
    "########" "#   #  #" "# . #  #" "# $ #  #" "#  @   #" "#   $ .#" "#  ##  #" "########",
};
#define LEVELS ((int)(sizeof levels / sizeof levels[0]))

static bool wall[BH][BW], target[BH][BW], box[BH][BW];
static int px, py, level, moves, pushes;
static bool won, all_clear;
static float win_t;

typedef struct { unsigned char px, py; signed char dx, dy; bool pushed; } Undo;
static Undo undo[MAX_UNDO];
static int undo_n;

static void load_level(int n) {
    level = n;
    moves = pushes = 0;
    undo_n = 0;
    won = all_clear = false;
    win_t = 0;
    memset(wall, 0, sizeof wall);
    memset(target, 0, sizeof target);
    memset(box, 0, sizeof box);
    const char *m = levels[n];
    for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) {
        char c = m[y * BW + x];
        wall[y][x] = c == '#';
        target[y][x] = c == '.' || c == '*' || c == '+';
        box[y][x] = c == '$' || c == '*';
        if (c == '@' || c == '+') { px = x; py = y; }
    }
}

static bool solved(void) {
    for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++)
        if (target[y][x] && !box[y][x]) return false;
    return true;
}

static void sfx_at(int x, int y) {
    if (target[y][x] && box[y][x]) c_sfx(SFX_SCORE);
    else c_sfx(SFX_TICK);
}

static void try_move(int dx, int dy) {
    int nx = px + dx, ny = py + dy;
    if (wall[ny][nx]) { c_sfx(SFX_ERROR); return; }
    if (box[ny][nx]) {
        int bx = nx + dx, by = ny + dy;
        if (wall[by][bx] || box[by][bx]) { c_sfx(SFX_ERROR); return; }
        if (undo_n < MAX_UNDO) undo[undo_n++] = (Undo){ (unsigned char)px, (unsigned char)py,
                                                        (signed char)dx, (signed char)dy, true };
        box[ny][nx] = false;
        box[by][bx] = true;
        pushes++;
        sfx_at(bx, by);
    } else {
        if (undo_n < MAX_UNDO) undo[undo_n++] = (Undo){ (unsigned char)px, (unsigned char)py,
                                                        (signed char)dx, (signed char)dy, false };
        c_sfx(SFX_MOVE);
    }
    px = nx; py = ny;
    moves++;
    if (solved()) {
        won = true;
        win_t = 0;
        all_clear = level == LEVELS - 1;
        c_sfx(SFX_LEVEL);
    }
}

void sokoban_kit_init(void) { load_level(0); }

void sokoban_kit_update(Input in, float dt) {
    if (won) {
        win_t += dt;
        if (in.confirm || in.action) {
            if (all_clear) load_level(0);
            else load_level(level + 1);
            c_sfx(SFX_CONFIRM);
        } else if (all_clear && in.restart) {
            load_level(0);
        }
        return;
    }
    if (in.restart) { load_level(level); c_sfx(SFX_SELECT); return; }

    if (in.rotate_ccw && undo_n > 0) {
        Undo u = undo[--undo_n];
        if (u.pushed) {
            box[u.py + u.dy * 2][u.px + u.dx * 2] = false;
            box[u.py + u.dy][u.px + u.dx] = true;
            pushes--;
        }
        px = u.px; py = u.py;
        if (moves > 0) moves--;
        c_sfx(SFX_MOVE);
        return;
    }

    if (in.up_pressed) try_move(0, -1);
    else if (in.down_pressed) try_move(0, 1);
    else if (in.left_pressed) try_move(-1, 0);
    else if (in.right_pressed) try_move(1, 0);

}

void sokoban_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_CREAM2);
    c_rect(OX - 5, OY - 5, BW * CELL + 10, BH * CELL + 10, P_CREAM);
    c_rect_lines(OX - 5, OY - 5, BW * CELL + 10, BH * CELL + 10, 2, P_PLUM);

    for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) {
        float cx = OX + x * CELL, cy = OY + y * CELL;
        if (wall[y][x]) {
            c_rect(cx, cy, CELL, CELL, P_LAVENDER);
            c_rect(cx + 2, cy + 2, CELL - 4, CELL - 9, (Color){ 206, 190, 231, 255 });
            c_rect(cx + 2, cy + CELL - 7, CELL - 4, 5, P_PLUM2);
            c_rect(cx + 3, cy + 3, 3, 2, P_CREAM);
            continue;
        }
        c_rect(cx, cy, CELL, CELL, ((x + y) & 1) ? P_CREAM2 : (Color){ 240, 227, 211, 255 });
        if (target[y][x]) {
            c_circle(cx + CELL * 0.5f, cy + CELL * 0.5f, 8, P_MINT);
            c_circle(cx + CELL * 0.5f, cy + CELL * 0.5f, 4, P_SAGE);
        }
        if (box[y][x]) {
            bool home = target[y][x];
            c_rect(cx + 4, cy + 5, CELL - 8, CELL - 9, home ? P_BUTTER : P_PEACH);
            c_rect_lines(cx + 4, cy + 5, CELL - 8, CELL - 9, 2, P_PLUM);
            c_line(cx + 8, cy + 9, cx + CELL - 8, cy + CELL - 9, (Color){ 61, 47, 66, 140 });
            c_line(cx + CELL - 8, cy + 9, cx + 8, cy + CELL - 9, (Color){ 61, 47, 66, 140 });
            c_rect(cx + 6, cy + 7, 5, 2, (Color){ 255, 248, 238, 180 });
            if (home) {
                c_rect_lines(cx + 2, cy + 3, CELL - 4, CELL - 5, 1, P_SAGE);
            }
        }
    }

    float fx = OX + px * CELL + CELL * 0.5f;
    float fy = OY + py * CELL + CELL * 0.5f;
    c_circle(fx, fy + 2, 10, (Color){ 61, 47, 66, 50 });
    c_circle(fx, fy, 10, P_SAGE);
    c_circle(fx - 3, fy - 2, 2, P_CREAM);
    c_circle(fx + 3, fy - 2, 2, P_CREAM);
    c_rect(fx - 4, fy + 2, 2, 2, P_ROSE);
    c_rect(fx + 2, fy + 2, 2, 2, P_ROSE);

    if (won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 160 });
        c_rect(SCREEN_W * 0.5f - 132, 82, 264, 106, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 132, 82, 264, 106, 3, P_PLUM);
        c_text_center(all_clear ? "ALL CLEAR" : "CRATE PLACED", SCREEN_W * 0.5f, 98, 24, P_SAGE);
        c_text_center(TextFormat("MOVES %d   PUSHES %d", moves, pushes),
                      SCREEN_W * 0.5f, 136, 12, P_PLUM);
        c_text_center(all_clear ? "ENTER OR R TO PLAY AGAIN" : "ENTER FOR NEXT ROOM",
                      SCREEN_W * 0.5f, 156, 8, P_PLUM2);
    }
}

const char *sokoban_kit_hud(void) {
    return TextFormat("LV %d/%d   MOVES %d   PUSH %d", level + 1, LEVELS, moves, pushes);
}
