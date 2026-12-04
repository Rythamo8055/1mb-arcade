#include "../core.h"
#include "../kits/mine_kit.h"
static void init(void) { mine_kit_setup(16, 16, 40); mine_kit_init(); }
static void update(Input in, float dt) { mine_kit_update(in, dt); }
static void draw(void) { mine_kit_draw(); }
static const char *hud(void) { return mine_kit_hud(); }
const Game GAME_MINEXL = { "DEEP FIELD", "minesweeper - 16 x 16 - 40 mines",
    init, update, draw, hud, "LEFT REVEAL   RIGHT FLAG/QUESTION   R RESTART", 0, 0 };
