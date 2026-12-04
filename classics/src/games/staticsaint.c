#include "../core.h"
#include "../kits/combat3d_kit.h"
static void init(void) { combat3d_kit_init(2); }
static void update(Input in, float dt) { combat3d_kit_update(in, dt); }
static void draw(void) { combat3d_kit_draw(); }
static const char *hud(void) { return combat3d_kit_hud(); }
const Game GAME_STATICSAINT = { "STATIC SAINT", "first-person escort - railgun the drone home",
    init, update, draw, hud, "ARROWS TURN/MOVE   SPACE RAILGUN   R RESTART", 0, 0 };
