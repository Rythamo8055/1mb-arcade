#include "../core.h"
#include "../kits/brick_kit.h"
static void init(void) { brick_kit_init(); }
static void update(Input in, float dt) { brick_kit_update(in, dt); }
static void draw(void) { brick_kit_draw(); }
static const char *hud(void) { return brick_kit_hud(); }
const Game GAME_BRICK = { "BRICK BUSTER", "breakout - 8x14 wall - 5 balls",
    init, update, draw, hud, "LEFT/RIGHT MOVE   SPACE SERVE", 0, 0 };
