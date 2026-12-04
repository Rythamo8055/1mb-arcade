#include "../core.h"
#include "../kits/merge_kit.h"
static void init(void) { merge_kit_init(); }
static void update(Input in, float dt) { merge_kit_update(in, dt); }
static void draw(void) { merge_kit_draw(); }
static const char *hud(void) { return merge_kit_hud(); }
const Game GAME_MERGE = { "NUMBER MERGE", "2048 - slide - merge - 2048 wins",
    init, update, draw, hud, "ARROWS / WASD SLIDE   R RESTART", 0, 0 };
