#include "../core.h"
#include "../kits/simon_kit.h"
static void init(void) { simon_kit_init(); }
static void update(Input in, float dt) { simon_kit_update(in, dt); }
static void draw(void) { simon_kit_draw(); }
static const char *hud(void) { return simon_kit_hud(); }
const Game GAME_SIMON = { "SIMON SAYS", "watch the pads - repeat the sequence",
    init, update, draw, hud, "ARROWS OR 1-4   MOUSE   R RESTART", 0, 0 };
