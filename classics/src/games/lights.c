#include "../core.h"
#include "../kits/lights_kit.h"
static void init(void) { lights_kit_init(); }
static void update(Input in, float dt) { lights_kit_update(in, dt); }
static void draw(void) { lights_kit_draw(); }
static const char *hud(void) { return lights_kit_hud(); }
const Game GAME_LIGHTS = { "LIGHTS OUT", "flip the cross - clear the board",
    init, update, draw, hud, "ARROWS MOVE   SPACE FLIP   MOUSE FLIP", 0, 0 };
