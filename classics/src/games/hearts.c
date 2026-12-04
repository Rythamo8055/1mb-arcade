#include "../core.h"
#include "../kits/hearts_kit.h"
static void init(void) { hearts_kit_init(); }
static void update(Input in, float dt) { hearts_kit_update(in, dt); }
static void draw(void) { hearts_kit_draw(); }
static const char *hud(void) { return hearts_kit_hud(); }
const Game GAME_HEARTS = { "HEART TRICK", "hearts - one hand - low score wins",
    init, update, draw, hud, "CLICK CARD   R RESTART", 0, 0 };
