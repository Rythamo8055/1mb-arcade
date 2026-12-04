#include "../core.h"
#include "../kits/sport3d_kit.h"

static void init(void) { sport3d_kit_init(0); }
static void update(Input in, float dt) { sport3d_kit_update(in, dt); }
static void draw(void) { sport3d_kit_draw(); }
static const char *hud(void) { return sport3d_kit_hud(); }

const Game GAME_ZEROGFOOTBALL = { "ZERO-G FOOTBALL",
    "zero-gravity arena football - first to three",
    init, update, draw, hud, "ARROWS MOVE   SPACE KICK   R RESTART", 0, 0 };
