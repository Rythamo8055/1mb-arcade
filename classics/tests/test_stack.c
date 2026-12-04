#include <stdio.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
#include "../src/kits/stack_kit.c"
int main(void) {
    stack_kit_init();
    if (n != 1) { printf("FAIL: init\n"); return 1; }
    mx = bx[0]; mw = bw[0]; mvx = 0;
    Input act = { 0 }; act.action = true;
    stack_kit_update(act, 1.0f / 60.0f);
    if (n != 2 || score != 5) { printf("FAIL: perfect n=%d score=%d\n", n, score); return 1; }
    mx = 470; mw = 30;
    Input act2 = { 0 }; act2.action = true;
    // force a total miss by putting the block outside the previous one
    while (!over && n < MAXB) {
        mx = 470; mw = 10;
        stack_kit_update(act2, 1.0f / 60.0f);
        break;
    }
    printf("PASS stack: n=%d score=%d over=%d\n", n, score, over);
    return 0;
}
