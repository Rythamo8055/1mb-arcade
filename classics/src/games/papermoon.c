#include "../core.h"
#include "../kits/dream3d_kit.h"
static void init(void) { dream3d_kit_init(1); }
static void update(Input in, float dt) { dream3d_kit_update(in, dt); }
static void draw(void) { dream3d_kit_draw(); }
static const char *hud(void) { return dream3d_kit_hud(); }
const Game GAME_PAPERMOON = { "PAPER MOON", "rotate a paper world - fold the path three times",
    init, update, draw, hud, "LEFT/RIGHT TURN   SPACE FOLD   ENTER MOON   R RESTART", 0, 0 };
