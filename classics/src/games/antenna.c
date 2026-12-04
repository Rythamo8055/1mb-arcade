#include "../core.h"
#include "../kits/tower3d_kit.h"
static void init(void) { tower3d_kit_init(0); }
static void update(Input in, float dt) { tower3d_kit_update(in, dt); }
static void draw(void) { tower3d_kit_draw(); }
static const char *hud(void) { return tower3d_kit_hud(); }
const Game GAME_ANTENNA = { "ANTENNA", "3D mast defense - shoot down five drone waves",
    init, update, draw, hud, "ARROWS AIM   SPACE FIRE   R RESTART", 0, 0 };
