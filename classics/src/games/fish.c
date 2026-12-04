#include "../core.h"
#include "../kits/fish_kit.h"
static void init(void) { fish_kit_init(); }
static void update(Input in, float dt) { fish_kit_update(in, dt); }
static void draw(void) { fish_kit_draw(); }
static const char *hud(void) { return fish_kit_hud(); }
const Game GAME_FISH = { "TINY CATCH", "cast the line - catch the pond",
    init, update, draw, hud, "LEFT/RIGHT MOVE   HOLD SPACE CAST   R RESTART", 0, 0 };
