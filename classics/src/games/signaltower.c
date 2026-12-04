#include "../core.h"
#include "../kits/tower3d_kit.h"
static void init(void) { tower3d_kit_init(3); }
static void update(Input in, float dt) { tower3d_kit_update(in, dt); }
static void draw(void) { tower3d_kit_draw(); }
static const char *hud(void) { return tower3d_kit_hud(); }
const Game GAME_SIGNAL_TOWER = { "SIGNAL TOWER", "3D beam puzzle - turn three relays, light three eyes",
    init, update, draw, hud, "UP/DOWN RELAY   LEFT/RIGHT TURN   ARROWS WALK   R RESTART", 0, 0 };
