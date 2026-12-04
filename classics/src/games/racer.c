#include "../core.h"
#include "../kits/racer_kit.h"
static void init(void) { racer_kit_init(); }
static void update(Input in, float dt) { racer_kit_update(in, dt); }
static void draw(void) { racer_kit_draw(); }
static const char *hud(void) { return racer_kit_hud(); }
const Game GAME_RACER = { "TURBO LANE", "endless traffic - survive and climb",
    init, update, draw, hud, "LEFT/RIGHT STEER   UP/DOWN SPEED   R RESTART", 0, 0 };
