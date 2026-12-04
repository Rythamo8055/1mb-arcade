#include "../core.h"
#include "../kits/vehicle3d_kit.h"
static void init(void) { vehicle3d_kit_init(2); }
static void update(Input in, float dt) { vehicle3d_kit_update(in, dt); }
static void draw(void) { vehicle3d_kit_draw(); }
static const char *hud(void) { return vehicle3d_kit_hud(); }
const Game GAME_MAGLEV = { "MAG LEV", "magnetic express - switch tracks at the forks",
    init, update, draw, hud, "LEFT/RIGHT SWITCH   SPACE BOOST   R RESTART", 0, 0 };
