#include "../core.h"
#include "../kits/lift_kit.h"
static void init(void) { lift_kit_init(); }
static void update(Input in, float dt) { lift_kit_update(in, dt); }
static void draw(void) { lift_kit_draw(); }
static const char *hud(void) { return lift_kit_hud(); }
const Game GAME_LIFT = { "ENDLESS LIFT", "carry passengers to their floors",
    init, update, draw, hud, "UP/DOWN MOVE   SPACE OPEN   R RESTART", 0, 0 };
