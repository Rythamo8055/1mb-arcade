#include "../core.h"
#include "../kits/gofish_kit.h"
static void init(void) { gofish_kit_init(); }
static void update(Input in, float dt) { gofish_kit_update(in, dt); }
static void draw(void) { gofish_kit_draw(); }
static const char *hud(void) { return gofish_kit_hud(); }
const Game GAME_GOFISH = { "GO FISH", "ask for a rank - collect books",
    init, update, draw, hud, "CLICK A CARD TO ASK   R RESTART", 0, 0 };
