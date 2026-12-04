#include "../core.h"
#include "../kits/stealth3d_kit.h"
static void init(void) { stealth3d_kit_init(0); }
static void update(Input in, float dt) { stealth3d_kit_update(in, dt); }
static void draw(void) { stealth3d_kit_draw(); }
static const char *hud(void) { return stealth3d_kit_hud(); }
const Game GAME_NIGHTSHIFT3D = { "NIGHT SHIFT 3D", "first-person stealth - steal three files",
    init, update, draw, hud, "ARROWS MOVE/TURN   ENTER USE   SPACE DISTRACT   C SNEAK   R RESTART", 0, 0 };
