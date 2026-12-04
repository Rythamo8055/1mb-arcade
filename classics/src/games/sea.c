#include "../core.h"
#include "../kits/sea_kit.h"
static void init(void) { sea_kit_init(); }
static void update(Input in, float dt) { sea_kit_update(in, dt); }
static void draw(void) { sea_kit_draw(); }
static const char *hud(void) { return sea_kit_hud(); }
const Game GAME_SEA = { "SEA SEARCH", "battleship - 10 x 10 - auto fleet",
    init, update, draw, hud, "CLICK ENEMY WATERS   R RESTART", 0, 0 };
