#include "../core.h"
#include "../kits/memory_kit.h"
static void init(void) { memory_kit_init(); }
static void update(Input in, float dt) { memory_kit_update(in, dt); }
static void draw(void) { memory_kit_draw(); }
static const char *hud(void) { return memory_kit_hud(); }
const Game GAME_MEMORY = { "MEMORY MATCH", "flip pairs - keep the turn",
    init, update, draw, hud, "CLICK CARDS   R RESTART", 0, 0 };
