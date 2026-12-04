#include "../core.h"
#include "../kits/platform_kit.h"
static void init(void) { platform_kit_init(); }
static void update(Input in, float dt) { platform_kit_update(in, dt); }
static void draw(void) { platform_kit_draw(); }
static const char *hud(void) { return platform_kit_hud(); }
const Game GAME_JUMP = { "JUMP KID", "infinite rooms - collect stars - reach the door",
    init, update, draw, hud, "ARROWS MOVE   SPACE/UP JUMP   R RESTART", 0, 0 };
