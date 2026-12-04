#include "../core.h"
#include "../kits/combat3d_kit.h"
static void init(void) { combat3d_kit_init(1); }
static void update(Input in, float dt) { combat3d_kit_update(in, dt); }
static void draw(void) { combat3d_kit_draw(); }
static const char *hud(void) { return combat3d_kit_hud(); }
const Game GAME_TIDEBREAK = { "TIDE BREAK", "first-person flood - shoot three valves and escape",
    init, update, draw, hud, "ARROWS TURN/MOVE   SPACE FIRE VALVES   R RESTART", 0, 0 };
