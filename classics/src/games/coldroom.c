#include "../core.h"
#include "../kits/stealth3d_kit.h"
static void init(void) { stealth3d_kit_init(4); }
static void update(Input in, float dt) { stealth3d_kit_update(in, dt); }
static void draw(void) { stealth3d_kit_draw(); }
static const char *hud(void) { return stealth3d_kit_hud(); }
const Game GAME_COLDROOM = { "COLD ROOM", "freezer horror - light three heaters before the cold",
    init, update, draw, hud, "ARROWS MOVE/TURN   ENTER USE   SPACE DISTRACT   C SNEAK   R RESTART", 0, 0 };
