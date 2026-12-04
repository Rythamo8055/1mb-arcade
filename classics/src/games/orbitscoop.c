#include "../core.h"
#include "../kits/vehicle3d_kit.h"
static void init(void) { vehicle3d_kit_init(3); }
static void update(Input in, float dt) { vehicle3d_kit_update(in, dt); }
static void draw(void) { vehicle3d_kit_draw(); }
static const char *hud(void) { return vehicle3d_kit_hud(); }
const Game GAME_ORBITSCOOP = { "ORBIT SCOOP", "salvage skiff - orbit the planet, scoop six chunks",
    init, update, draw, hud, "L/R ORBIT   UP/DOWN ALT   SPACE FIRE   R RESTART", 0, 0 };
