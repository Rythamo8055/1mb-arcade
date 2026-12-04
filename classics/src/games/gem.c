#include "../core.h"
#include "../kits/gem_kit.h"
static void init(void) { gem_kit_init(); }
static void update(Input in, float dt) { gem_kit_update(in, dt); }
static void draw(void) { gem_kit_draw(); }
static const char *hud(void) { return gem_kit_hud(); }
const Game GAME_GEM = { "GEM SWAP", "match-3 - 30 moves - cascade",
    init, update, draw, hud, "ARROWS MOVE   SPACE SWAP   MOUSE SWAP", 0, 0 };
