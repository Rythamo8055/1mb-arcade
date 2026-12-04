#include "../core.h"
#include "../kits/dream3d_kit.h"
static void init(void) { dream3d_kit_init(2); }
static void update(Input in, float dt) { dream3d_kit_update(in, dt); }
static void draw(void) { dream3d_kit_draw(); }
static const char *hud(void) { return dream3d_kit_hud(); }
const Game GAME_TAPELOOP = { "TAPE LOOP", "a twenty second room - rewind your mistakes",
    init, update, draw, hud, "ARROWS MOVE   SPACE REWIND   R RESTART", 0, 0 };
