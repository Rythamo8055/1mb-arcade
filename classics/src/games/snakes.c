#include "../core.h"
#include "../kits/snakes_kit.h"
static void init(void) { snakes_kit_init(); }
static void update(Input in, float dt) { snakes_kit_update(in, dt); }
static void draw(void) { snakes_kit_draw(); }
static const char *hud(void) { return snakes_kit_hud(); }
const Game GAME_SNAKES = { "SNAKES & LADDERS", "roll - climb - slide - race to 100",
    init, update, draw, hud, "SPACE ROLL   R RESTART", 0, 0 };
