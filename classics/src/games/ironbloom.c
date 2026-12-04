#include "../core.h"
#include "../kits/ironbloom_kit.h"
static void init(void) { ironbloom_kit_init(); }
static void update(Input in, float dt) { ironbloom_kit_update(in, dt); }
static void draw(void) { ironbloom_kit_draw(); }
static const char *hud(void) { return ironbloom_kit_hud(); }
const Game GAME_IRONBLOOM = { "IRON BLOOM", "third-person boss fight - prune the iron garden",
    init, update, draw, hud, "ARROWS MOVE   SPACE PRUNE   R RESTART", 0, 0 };
