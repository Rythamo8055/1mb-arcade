#include "../core.h"
#include "../kits/dream3d_kit.h"
static void init(void) { dream3d_kit_init(4); }
static void update(Input in, float dt) { dream3d_kit_update(in, dt); }
static void draw(void) { dream3d_kit_draw(); }
static const char *hud(void) { return dream3d_kit_hud(); }
const Game GAME_LASTWINDOW = { "THE LAST WINDOW", "three windows - choose the memories in order",
    init, update, draw, hud, "ARROWS LOOK   ENTER REMEMBER   R RESTART", 0, 0 };
