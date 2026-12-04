#include "../core.h"
#include "../kits/hero3d_kit.h"
static void init(void) { hero3d_kit_init(2); }
static void update(Input in, float dt) { hero3d_kit_update(in, dt); }
static void draw(void) { hero3d_kit_draw(); }
static const char *hud(void) { return hero3d_kit_hud(); }
const Game GAME_DUNETOW = { "DUNE TOW", "third-person escort - drag the broken rover to the gate",
    init, update, draw, hud, "ARROWS MOVE   STAY NEAR TO TOW   R RESTART", 0, 0 };
