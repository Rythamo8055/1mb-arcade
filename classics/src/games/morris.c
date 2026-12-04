#include "../core.h"
#include "../kits/morris_kit.h"
static void init(void) { morris_kit_init(); }
static void update(Input in, float dt) { morris_kit_update(in, dt); }
static void draw(void) { morris_kit_draw(); }
static const char *hud(void) { return morris_kit_hud(); }
const Game GAME_MORRIS = { "NINE MEN'S MORRIS", "place - move - line up three",
    init, update, draw, hud, "CLICK A POINT / PIECE   R RESTART", 0, 0 };
