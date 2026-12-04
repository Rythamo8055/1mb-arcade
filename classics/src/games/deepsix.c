#include "../core.h"
#include "../kits/deepsix_kit.h"
static void init(void) { deepsix_kit_init(); }
static void update(Input in, float dt) { deepsix_kit_update(in, dt); }
static void draw(void) { deepsix_kit_draw(); }
static const char *hud(void) { return deepsix_kit_hud(); }
const Game GAME_DEEPSIX = { "DEEP SIX", "first-person salvage dive - three cores, one exit",
    init, update, draw, hud, "WASD MOVE   ARROWS TURN   Q/E STRAFE   R RESTART", 0, 0 };
