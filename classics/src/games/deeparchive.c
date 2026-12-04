#include "../core.h"
#include "../kits/puzzle3d_kit.h"
static void init(void) { puzzle3d_kit_init(3); }
static void update(Input in, float dt) { puzzle3d_kit_update(in, dt); }
static void draw(void) { puzzle3d_kit_draw(); }
static const char *hud(void) { return puzzle3d_kit_hud(); }
const Game GAME_DEEPARCHIVE = { "DEEP ARCHIVE", "first-person puzzle - scan four glyphs in the dark",
    init, update, draw, hud, "ARROWS MOVE/TURN   ENTER SCAN   R RESTART", 0, 0 };
