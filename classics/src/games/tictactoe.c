#include "../core.h"
#include "../kits/tictactoe_kit.h"
static void init(void) { tictactoe_kit_init(); }
static void update(Input in, float dt) { tictactoe_kit_update(in, dt); }
static void draw(void) { tictactoe_kit_draw(); }
static const char *hud(void) { return tictactoe_kit_hud(); }
const Game GAME_TICTACTOE = { "TIC TAC TOE", "three in a row - P1 vs CPU or P2",
    init, update, draw, hud, "CLICK A SQUARE   R RESTART", 0, 0 };
