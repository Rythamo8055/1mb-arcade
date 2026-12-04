#include "../core.h"
#include "../kits/city_kit.h"
static void init(void) { city_kit_init(); }
static void update(Input in, float dt) { city_kit_update(in, dt); }
static void draw(void) { city_kit_draw(); }
static const char *hud(void) { return city_kit_hud(); }
const Game GAME_BYTECITY = { "BYTE CITY 3D", "third-person city - steal cars - lose the heat",
    init, update, draw, hud, "ARROWS MOVE/DRIVE   ENTER CAR/EXIT   SPACE BRAKE   R RESTART", 0, 0 };
