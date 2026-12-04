#include "../core.h"
#include "../kits/domino_kit.h"
static void init(void) { domino_kit_init(); }
static void update(Input in, float dt) { domino_kit_update(in, dt); }
static void draw(void) { domino_kit_draw(); }
static const char *hud(void) { return domino_kit_hud(); }
const Game GAME_DOMINO = { "DOMINOES", "match the ends - empty your hand",
    init, update, draw, hud, "CLICK A TILE   R RESTART", 0, 0 };
