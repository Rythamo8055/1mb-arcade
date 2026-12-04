#include <stdio.h>
#include <math.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }
void c_shake(float amount) { (void)amount; }
bool CheckCollisionPointRec(Vector2 p, Rectangle r) {
    return p.x >= r.x && p.x <= r.x + r.width && p.y >= r.y && p.y <= r.y + r.height;
}

#include "../src/kits/tower_kit.c"

static int tick(Input in) { tower_kit_update(in, 1.0f / 60.0f); return 0; }

int main(void) {
    tower_kit_init();
    if (gold != 140 || base_hp != 20 || wave != 0) { printf("FAIL: init\n"); return 1; }
    if (!blocked[1][0] || !blocked[1][8] || !blocked[7][11]) { printf("FAIL: path\n"); return 1; }

    // Can't build on the path, can build on grass.
    int g0 = gold;
    place_tower(3, 1);
    if (ntowers != 0 || gold != g0) { printf("FAIL: built on path\n"); return 1; }
    place_tower(3, 0);
    if (ntowers != 1 || gold != g0 - 50) { printf("FAIL: no build\n"); return 1; }
    sell_tower(3, 0);
    if (ntowers != 0 || gold != g0 - 25) { printf("FAIL: no sell gold=%d want %d\n", gold, g0 - 25); return 1; }

    // A few towers should hold wave 1.
    gold = 1000;
    place_tower(3, 0);
    place_tower(5, 0);
    place_tower(7, 3);
    place_tower(4, 5);
    Input start = { 0 };
    start.confirm = true;
    tick(start);
    if (!wave_active || wave != 1) { printf("FAIL: no wave start\n"); return 1; }

    int seen = 0;
    for (int i = 0; i < 60 * 45; i++) {
        tick((Input){ 0 });
        for (int k = 0; k < MAXEN; k++) if (foes[k].alive) seen = 1;
        if (won || over) break;
    }
    if (!seen) { printf("FAIL: no enemies spawned\n"); return 1; }
    if (score <= 0 || gold <= 140) { printf("FAIL: no rewards score=%d gold=%d\n", score, gold); return 1; }
    if (over) { printf("FAIL: base fell with four towers\n"); return 1; }

    printf("PASS tower: wave=%d gold=%d base=%d score=%d towers=%d\n",
           wave, gold, base_hp, score, ntowers);
    return 0;
}
