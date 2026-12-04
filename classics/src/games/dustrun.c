#include "../core.h"
#include "../kits/vehicle3d_kit.h"
static void init(void) { vehicle3d_kit_init(0); }
static void update(Input in, float dt) { vehicle3d_kit_update(in, dt); }
static void draw(void) { vehicle3d_kit_draw(); }
static const char *hud(void) { return vehicle3d_kit_hud(); }
const Game GAME_DUSTRUN = { "DUST RUN", "hoverbike canyon sprint - thread the rock gates",
    init, update, draw, hud, "ARROWS STEER   SPACE FIRE   R RESTART", 0, 0 };
