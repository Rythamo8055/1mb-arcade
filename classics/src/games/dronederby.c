#include "../core.h"
#include "../kits/sport3d_kit.h"

static void init(void) { sport3d_kit_init(1); }
static void update(Input in, float dt) { sport3d_kit_update(in, dt); }
static void draw(void) { sport3d_kit_draw(); }
static const char *hud(void) { return sport3d_kit_hud(); }

const Game GAME_DRONEDERBY = { "DRONE DERBY",
    "six-gate drone race - beat the clock",
    init, update, draw, hud, "ARROWS STEER   SPACE BOOST   R RESTART", 0, 0 };
