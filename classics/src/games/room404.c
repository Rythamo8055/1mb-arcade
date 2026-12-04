#include "../core.h"
#include "../kits/puzzle3d_kit.h"
static void init(void) { puzzle3d_kit_init(0); }
static void update(Input in, float dt) { puzzle3d_kit_update(in, dt); }
static void draw(void) { puzzle3d_kit_draw(); }
static const char *hud(void) { return puzzle3d_kit_hud(); }
const Game GAME_ROOM404 = { "ROOM 404", "first-person puzzle - the room that rearranges",
    init, update, draw, hud, "ARROWS MOVE/TURN   ENTER PLATE   R RESTART", 0, 0 };
