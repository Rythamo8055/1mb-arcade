#include "../core.h"
#include "../kits/bounce_kit.h"
static void init(void) { bounce_kit_init(); }
static void update(Input in, float dt) { bounce_kit_update(in, dt); }
static void draw(void) { bounce_kit_draw(); }
static const char *hud(void) { return bounce_kit_hud(); }
const Game GAME_BOUNCE = { "BOUNCE UP", "climb the pastel platforms",
    init, update, draw, hud, "LEFT/RIGHT MOVE   R RESTART", 0, 0 };
