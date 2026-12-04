#include "../core.h"
#include "../kits/dream3d_kit.h"
static void init(void) { dream3d_kit_init(3); }
static void update(Input in, float dt) { dream3d_kit_update(in, dt); }
static void draw(void) { dream3d_kit_draw(); }
static const char *hud(void) { return dream3d_kit_hud(); }
const Game GAME_SMALLGOD = { "SMALL GOD", "a tiny planet - terraform three places - complete the biome",
    init, update, draw, hud, "ARROWS ORBIT   ENTER TERRAFORM/COMPLETE   R RESTART", 0, 0 };
