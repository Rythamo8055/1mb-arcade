#include <stdio.h>
#include <string.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }

#include "../src/kits/sokoban_kit.c"

static void tick(Input in) { sokoban_kit_update(in, 1.0f / 60.0f); }

int main(void) {
    sokoban_kit_init();
    if (level != 0 || moves != 0 || pushes != 0) { printf("FAIL: init\n"); return 1; }

    // Every room has the same number of crates and pads.
    for (int i = 0; i < LEVELS; i++) {
        load_level(i);
        int nb = 0, nt = 0;
        for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) {
            if (box[y][x]) nb++;
            if (target[y][x]) nt++;
        }
        if (nb == 0 || nb != nt) { printf("FAIL: room %d crates %d pads %d\n", i + 1, nb, nt); return 1; }
        if (wall[py][px]) { printf("FAIL: spawn in wall room %d\n", i + 1); return 1; }
    }

    // Room 1: one push up solves it.
    load_level(0);
    Input up = { 0 };
    up.up_pressed = true;
    tick(up);
    if (!won) { printf("FAIL: room 1 not solved\n"); return 1; }
    if (moves != 1 || pushes != 1) { printf("FAIL: counts moves=%d pushes=%d\n", moves, pushes); return 1; }

    Input enter = { 0 };
    enter.confirm = true;
    tick(enter);
    if (level != 1 || won) { printf("FAIL: next room %d won=%d\n", level, won); return 1; }

    // Undo restores the player and move count.
    Input right = { 0 };
    right.right_pressed = true;
    int x0 = px, y0 = py;
    tick(right);
    if (px == x0 && py == y0) { printf("FAIL: no move for undo\n"); return 1; }
    Input undo = { 0 };
    undo.rotate_ccw = true;
    tick(undo);
    if (px != x0 || py != y0 || moves != 0) {
        printf("FAIL: undo pos=%d,%d want=%d,%d moves=%d\n", px, py, x0, y0, moves);
        return 1;
    }

    printf("PASS sokoban: rooms=%d moves=%d pushes=%d\n", LEVELS, moves, pushes);
    return 0;
}
