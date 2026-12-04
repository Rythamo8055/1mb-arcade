#include "../core.h"
#include "../kits/sport3d_kit.h"

static void init(void) { sport3d_kit_init(4); }
static void update(Input in, float dt) { sport3d_kit_update(in, dt); }
static void draw(void) { sport3d_kit_draw(); }
static const char *hud(void) { return sport3d_kit_hud(); }

const Game GAME_BOWLING3D = { "BOWLING 3D",
    "five frames on the neon lane",
    init, update, draw, hud, "ARROWS AIM/SPIN   HOLD SPACE   RELEASE   R RESTART", 0, 0 };
