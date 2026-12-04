#include "../core.h"
#include "../kits/sport3d_kit.h"

static void init(void) { sport3d_kit_init(2); }
static void update(Input in, float dt) { sport3d_kit_update(in, dt); }
static void draw(void) { sport3d_kit_draw(); }
static const char *hud(void) { return sport3d_kit_hud(); }

const Game GAME_SPLASHCOURT = { "SPLASH COURT",
    "three-dimensional volleyball - first to five",
    init, update, draw, hud, "LEFT/RIGHT MOVE   UP JUMP   SPACE HIT   R RESTART", 0, 0 };
