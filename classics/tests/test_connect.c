#include <stdio.h>
#include <string.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
static bool two;
static Input p2;
bool core_two_player(void) { return two; }
Input core_p2_input(void) { return p2; }

#include "../src/kits/connect_kit.c"

int main(void) {
    connect_kit_init();
    if (turn != 1) { printf("FAIL: init turn\n"); return 1; }
    int y = play(3, 1, false);
    if (y != 5 || bd[3][5] != 1) { printf("FAIL: drop y=%d\n", y); return 1; }
    int y2 = play(3, 2, false);
    if (y2 != 4) { printf("FAIL: stack y=%d\n", y2); return 1; }

    memset(bd, 0, sizeof bd);
    for (int x = 0; x < 4; x++) bd[x][2] = 1;
    if (!check4(3, 2, 1)) { printf("FAIL: horizontal four\n"); return 1; }
    memset(bd, 0, sizeof bd);
    for (int y = 0; y < 4; y++) bd[2][y] = 2;
    if (!check4(2, 2, 2)) { printf("FAIL: vertical four\n"); return 1; }

    two = true;
    connect_kit_init();
    Input act = { 0 };
    act.action = true;
    col[0] = 3;
    connect_kit_update(act, 1.0f / 60.0f);
    p2 = (Input){ 0 }; p2.action = true;
    col[1] = 2;
    connect_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (turn != 1 || bd[3][5] != 1 || bd[2][5] != 2 || cpu_t != 0) {
        printf("FAIL: 2p connect turn=%d a=%d b=%d\n", turn, bd[3][5], bd[2][5]);
        return 1;
    }

    printf("PASS connect: drop=%d stack=%d 2p=ok\n", y, y2);
    return 0;
}
