#include "../core.h"
#include "../kits/dig_kit.h"
static void init(void) { dig_kit_init(); }
static void update(Input in, float dt) { dig_kit_update(in, dt); }
static void draw(void) { dig_kit_draw(); }
static const char *hud(void) { return dig_kit_hud(); }
const Game GAME_DIG = { "GARDEN DIG", "dig the garden - collect every gem",
    init, update, draw, hud, "ARROWS DIG   R RESTART", 0, 0 };
