#include "../core.h"
#include "../kits/vehicle3d_kit.h"
static void init(void) { vehicle3d_kit_init(4); }
static void update(Input in, float dt) { vehicle3d_kit_update(in, dt); }
static void draw(void) { vehicle3d_kit_draw(); }
static const char *hud(void) { return vehicle3d_kit_hud(); }
const Game GAME_TOWERLIFT = { "TOWER LIFT", "vertical cargo shaft - grab and deliver four crates",
    init, update, draw, hud, "UP/DOWN RIDE   SPACE BOOST   ENTER GRAB/DROP   R RESTART", 0, 0 };
