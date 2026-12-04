#include "../core.h"
#include "../kits/gravityrun_kit.h"
static void init(void) { gravityrun_kit_init(); }
static void update(Input in, float dt) { gravityrun_kit_update(in, dt); }
static void draw(void) { gravityrun_kit_draw(); }
static const char *hud(void) { return gravityrun_kit_hud(); }
const Game GAME_GRAVITYRUN = { "GRAVITY RUN", "first-person tunnel courier - ride the mass driver",
    init, update, draw, hud, "ARROWS STEER   SPACE FIRE   R RESTART", 0, 0 };
