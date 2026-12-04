#include "../core.h"
#include "../kits/lum_kit.h"
static void init(void) { lum_kit_init(); }
static void update(Input in, float dt) { lum_kit_update(in, dt); }
static void draw(void) { lum_kit_draw(); }
static const char *hud(void) { return lum_kit_hud(); }
const Game GAME_LUM = { "LUM", "the last candle - wax is light, health and bridge",
    init, update, draw, hud, "LEFT/RIGHT MOVE   SPACE/UP JUMP   DOWN DRIP WAX   R RESTART", 0, 0 };
