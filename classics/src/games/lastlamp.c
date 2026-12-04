#include "../core.h"
#include "../kits/combat3d_kit.h"
static void init(void) { combat3d_kit_init(4); }
static void update(Input in, float dt) { combat3d_kit_update(in, dt); }
static void draw(void) { combat3d_kit_draw(); }
static const char *hud(void) { return combat3d_kit_hud(); }
const Game GAME_LASTLAMP = { "LAST LAMP", "first-person dark maze - light three lamps and leave",
    init, update, draw, hud, "ARROWS TURN/MOVE   SPACE REPEL   ENTER LIGHT   R RESTART", 0, 0 };
