#include "../core.h"
#include "../kits/mancala_kit.h"
static void init(void) { mancala_kit_init(); }
static void update(Input in, float dt) { mancala_kit_update(in, dt); }
static void draw(void) { mancala_kit_draw(); }
static const char *hud(void) { return mancala_kit_hud(); }
const Game GAME_MANCALA = { "MANCALA", "sow the stones - fill your store",
    init, update, draw, hud, "CLICK YOUR PIT   R RESTART", 0, 0 };
