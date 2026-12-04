#include "../core.h"
#include "../kits/mugshot_kit.h"
static void init(void) { mugshot_kit_init(); }
static void update(Input in, float dt) { mugshot_kit_update(in, dt); }
static void draw(void) { mugshot_kit_draw(); }
static const char *hud(void) { return mugshot_kit_hud(); }
const Game GAME_MUGSHOT = { "MUGSHOT", "a photo booth - move the face - beat the shutter",
    init, update, draw, hud, "LEFT/RIGHT MOUTH   UP/DOWN BROWS   1 EYES   2 CHEEKS   SPACE SNAP   R RESTART", 0, 0 };
