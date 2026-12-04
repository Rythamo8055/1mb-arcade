#include "../core.h"
#include "../kits/hero3d_kit.h"
static void init(void) { hero3d_kit_init(0); }
static void update(Input in, float dt) { hero3d_kit_update(in, dt); }
static void draw(void) { hero3d_kit_draw(); }
static const char *hud(void) { return hero3d_kit_hud(); }
const Game GAME_MOSSKNIGHT = { "MOSS KNIGHT", "third-person boss duel - cut the garden's heart",
    init, update, draw, hud, "ARROWS MOVE   SPACE SLASH   R RESTART", 0, 0 };
