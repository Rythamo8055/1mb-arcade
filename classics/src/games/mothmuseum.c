#include "../core.h"
#include "../kits/dream3d_kit.h"
static void init(void) { dream3d_kit_init(0); }
static void update(Input in, float dt) { dream3d_kit_update(in, dt); }
static void draw(void) { dream3d_kit_draw(); }
static const char *hud(void) { return dream3d_kit_hud(); }
const Game GAME_MOTHMUSEUM = { "MOTH MUSEUM", "a moth in a dark museum - light three exhibits",
    init, update, draw, hud, "ARROWS FLY   SPACE DART   R RESTART", 0, 0 };
