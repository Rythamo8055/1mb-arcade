#include "../core.h"
#include "../kits/boom_kit.h"
static void init(void) { boom_kit_init(); }
static void update(Input in, float dt) { boom_kit_update(in, dt); }
static void draw(void) { boom_kit_draw(); }
static const char *hud(void) { return boom_kit_hud(); }
const Game GAME_BOOM = { "BOOM GARDEN", "clear the hedges - dodge the blast",
    init, update, draw, hud, "ARROWS MOVE   SPACE BOMB   R RESTART", 0, 0 };
