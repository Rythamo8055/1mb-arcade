#include "../core.h"
#include "../kits/dice_kit.h"
static void init(void) { dice_kit_init(); }
static void update(Input in, float dt) { dice_kit_update(in, dt); }
static void draw(void) { dice_kit_draw(); }
static const char *hud(void) { return dice_kit_hud(); }
const Game GAME_DICE = { "POKER DICE", "five hands - hold and reroll",
    init, update, draw, hud, "1-5 HOLD   SPACE ROLL/SCORE   R RESTART", 0, 0 };
