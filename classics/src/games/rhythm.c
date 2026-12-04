#include "../core.h"
#include "../kits/rhythm_kit.h"
static void init(void) { rhythm_kit_init(); }
static void update(Input in, float dt) { rhythm_kit_update(in, dt); }
static void draw(void) { rhythm_kit_draw(); }
static const char *hud(void) { return rhythm_kit_hud(); }
const Game GAME_RHYTHM = { "RHYTHM TAP", "tap the four lanes on the beat",
    init, update, draw, hud, "1-4 OR ARROWS TAP   R RESTART", 0, 0 };
