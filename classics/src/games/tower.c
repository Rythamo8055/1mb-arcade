#include "../core.h"
#include "../kits/tower_kit.h"
static void init(void) { tower_kit_init(); }
static void update(Input in, float dt) { tower_kit_update(in, dt); }
static void draw(void) { tower_kit_draw(); }
static const char *hud(void) { return tower_kit_hud(); }
const Game GAME_TOWER = { "TINY TOWERS", "build towers - defend the garden",
    init, update, draw, hud, "1-3 PICK   CLICK BUILD   RMB SELL   ENTER WAVE", 0, 0 };
