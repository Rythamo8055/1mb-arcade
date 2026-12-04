#include "../core.h"
#include "../kits/tower3d_kit.h"
static void init(void) { tower3d_kit_init(1); }
static void update(Input in, float dt) { tower3d_kit_update(in, dt); }
static void draw(void) { tower3d_kit_draw(); }
static const char *hud(void) { return tower3d_kit_hud(); }
const Game GAME_SWARM_GARDEN = { "SWARM GARDEN", "3D garden defense - plant three turrets and hold the tree",
    init, update, draw, hud, "ARROWS PLOT   ENTER PLANT   R RESTART", 0, 0 };
