#include "../core.h"
#include "../kits/hopper_kit.h"
static void init(void) { hopper_kit_init(); }
static void update(Input in, float dt) { hopper_kit_update(in, dt); }
static void draw(void) { hopper_kit_draw(); }
static const char *hud(void) { return hopper_kit_hud(); }
const Game GAME_HOPPER = { "ROAD HOPPER", "frogger - endless levels - 5 homes - 30s - 3 frogs",
    init, update, draw, hud, "ARROWS / WASD HOP   R RESTART", 0, 0 };
