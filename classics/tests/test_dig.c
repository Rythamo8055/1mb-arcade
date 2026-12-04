#include <stdio.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }
void c_shake(float amount) { (void)amount; }

#include "../src/kits/dig_kit.c"

static Input dir(int dx, int dy) {
    Input in = { 0 };
    if (dx < 0) in.left_pressed = true;
    if (dx > 0) in.right_pressed = true;
    if (dy < 0) in.up_pressed = true;
    if (dy > 0) in.down_pressed = true;
    return in;
}

static int tick(Input in) {
    dig_kit_update(in, 1.0f / 60.0f);
    return 0;
}

int main(void) {
    dig_kit_init();
    if (gems != 6 || total_gems != 6) {
        printf("FAIL: gem count %d/%d\n", gems, total_gems);
        return 1;
    }
    if (grid[1][1] != 1) { printf("FAIL: spawn not tunnel\n"); return 1; }

    int x0 = px;
    tick(dir(1, 0));
    if (px != x0 + 1) { printf("FAIL: no move\n"); return 1; }
    if (grid[py][px] != 1) { printf("FAIL: no dig\n"); return 1; }

    // Walking into a rock is blocked.
    int y = 2, x = 3;
    if (grid[y][x] != 2) { printf("FAIL: expected rock at 3,2\n"); return 1; }
    px = 2; py = 2;
    tick(dir(1, 0));
    if (px != 2) { printf("FAIL: walked into rock\n"); return 1; }

    // Rock falls one cell when the cell below is a tunnel.
    grid[3][5] = 2;
    grid[4][5] = 1;
    px = 10; py = 7;
    fall_rocks();
    if (grid[3][5] != 1 || grid[4][5] != 2) { printf("FAIL: rock did not fall\n"); return 1; }

    // A falling rock crushes the player and costs a life.
    int lives0 = lives;
    grid[3][5] = 2;
    grid[4][5] = 1;
    px = 5; py = 4;
    fall_rocks();
    if (lives != lives0 - 1) { printf("FAIL: crush did not cost life\n"); return 1; }

    // Water/exit is locked while gems remain.
    load_level(0);
    gems = 1;
    px = 13; py = 1;
    tick(dir(1, 0));
    if (px != 13) { printf("FAIL: locked exit was entered\n"); return 1; }
    if (msg_t <= 0) { printf("FAIL: no locked message\n"); return 1; }

    // With every gem collected the exit wins the room.
    gems = 0;
    tick(dir(1, 0));
    if (!won || level != 0) { printf("FAIL: exit did not win\n"); return 1; }

    Input enter = { 0 };
    enter.confirm = true;
    tick(enter);
    if (level != 1) { printf("FAIL: no next room %d\n", level); return 1; }
    if (gems != total_gems || total_gems == 0) { printf("FAIL: level 2 gems\n"); return 1; }

    printf("PASS dig: gems=%d/%d lives=%d level=%d score=%d\n",
           total_gems - gems, total_gems, lives, level, score);
    return 0;
}
