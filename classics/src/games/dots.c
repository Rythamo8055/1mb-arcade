#include "../core.h"
#include "../kits/dots_kit.h"
static void init(void) { dots_kit_init(); }
static void update(Input in, float dt) { dots_kit_update(in, dt); }
static void draw(void) { dots_kit_draw(); }
static const char *hud(void) { return dots_kit_hud(); }
const Game GAME_DOTS = { "DOTS & BOXES", "claim lines - close the boxes",
    init, update, draw, hud, "CLICK AN EDGE   R RESTART", 0, 0 };
