#include "../core.h"
#include "../kits/skyline_kit.h"
static void init(void) { skyline_kit_init(); }
static void update(Input in, float dt) { skyline_kit_update(in, dt); }
static void draw(void) { skyline_kit_draw(); }
static const char *hud(void) { return skyline_kit_hud(); }
const Game GAME_SKYLINE = { "SKYLINE HEIST", "third-person rooftop chase - take the skyline",
    init, update, draw, hud, "ARROWS MOVE   SPACE JUMP/GLIDE   R RESTART", 0, 0 };
