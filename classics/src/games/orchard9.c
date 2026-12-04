#include "../core.h"
#include "../kits/hero3d_kit.h"
static void init(void) { hero3d_kit_init(4); }
static void update(Input in, float dt) { hero3d_kit_update(in, dt); }
static void draw(void) { hero3d_kit_draw(); }
static const char *hud(void) { return hero3d_kit_hud(); }
const Game GAME_ORCHARD9 = { "ORCHARD 9", "third-person repair run - wake the metal orchard",
    init, update, draw, hud, "ARROWS MOVE   TOUCH SEEDS / NODES   R RESTART", 0, 0 };
