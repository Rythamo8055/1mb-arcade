#include "../core.h"
#include "../kits/stack_kit.h"
static void init(void) { stack_kit_init(); }
static void update(Input in, float dt) { stack_kit_update(in, dt); }
static void draw(void) { stack_kit_draw(); }
static const char *hud(void) { return stack_kit_hud(); }
const Game GAME_STACK = { "TOWER STACK", "drop blocks - keep the tower alive",
    init, update, draw, hud, "SPACE DROP   R RESTART", 0, 0 };
