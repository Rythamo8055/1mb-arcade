#include "../core.h"
#include "../kits/puzzle3d_kit.h"
static void init(void) { puzzle3d_kit_init(2); }
static void update(Input in, float dt) { puzzle3d_kit_update(in, dt); }
static void draw(void) { puzzle3d_kit_draw(); }
static const char *hud(void) { return puzzle3d_kit_hud(); }
const Game GAME_LIGHTWELL = { "LIGHTWELL", "first-person puzzle - bend the beam with three mirrors",
    init, update, draw, hud, "ARROWS MOVE/TURN   L/R ROTATE MIRROR   R RESTART", 0, 0 };
