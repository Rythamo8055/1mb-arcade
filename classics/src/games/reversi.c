#include "../core.h"
#include "../kits/reversi_kit.h"
static void init(void) { reversi_kit_init(); }
static void update(Input in, float dt) { reversi_kit_update(in, dt); }
static void draw(void) { reversi_kit_draw(); }
static const char *hud(void) { return reversi_kit_hud(); }
const Game GAME_REVERSI = { "FLIP FIELD", "reversi - flip the most discs",
    init, update, draw, hud, "CLICK / P1 ARROWS+ENTER / P2 WASD+F   R RESTART", 0, 0 };
