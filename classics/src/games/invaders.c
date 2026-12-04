#include "../core.h"
#include "../kits/invader_kit.h"
static void init(void) { invader_kit_init(); }
static void update(Input in, float dt) { invader_kit_update(in, dt); }
static void draw(void) { invader_kit_draw(); }
static const char *hud(void) { return invader_kit_hud(); }
const Game GAME_INVADERS = { "SPACE RAIDERS", "space invaders - 5x11 - 3 lives",
    init, update, draw, hud, "LEFT/RIGHT MOVE   SPACE FIRE", 0, 0 };
