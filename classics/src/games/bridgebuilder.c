#include "../core.h"
#include "../kits/tower3d_kit.h"
static void init(void) { tower3d_kit_init(2); }
static void update(Input in, float dt) { tower3d_kit_update(in, dt); }
static void draw(void) { tower3d_kit_draw(); }
static const char *hud(void) { return tower3d_kit_hud(); }
const Game GAME_BRIDGE_BUILDER = { "BRIDGE BUILDER", "3D block placement - span the gap and reach the gate",
    init, update, draw, hud, "ARROWS WALK   SPACE PLACE BLOCK   R RESTART", 0, 0 };
