#include "../core.h"
#include "../kits/pyramid_kit.h"
static void init(void) { pyramid_kit_init(); }
static void update(Input in, float dt) { pyramid_kit_update(in, dt); }
static void draw(void) { pyramid_kit_draw(); }
static const char *hud(void) { return pyramid_kit_hud(); }
const Game GAME_PYRAMID = { "PAIR PYRAMID", "pyramid solitaire - pair cards to 13",
    init, update, draw, hud, "CLICK TWO CARDS   K REMOVES   R NEW DEAL", 0, 0 };
