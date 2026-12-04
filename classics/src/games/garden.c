#include "../core.h"
#include "../kits/garden_kit.h"
static void init(void) { garden_kit_init(); }
static void update(Input in, float dt) { garden_kit_update(in, dt); }
static void draw(void) { garden_kit_draw(); }
static const char *hud(void) { return garden_kit_hud(); }
const Game GAME_GARDEN = { "PIXEL GARDEN", "plant - water - harvest ten blooms",
    init, update, draw, hud, "CLICK PLOT   R RESTART", 0, 0 };
