#include "../core.h"
#include "../kits/rock_kit.h"
static void init(void) { rock_kit_init(); }
static void update(Input in, float dt) { rock_kit_update(in, dt); }
static void draw(void) { rock_kit_draw(); }
static const char *hud(void) { return rock_kit_hud(); }
const Game GAME_ROCK = { "ROCK STORM", "asteroids - 3 ships - wrap - split",
    init, update, draw, hud, "LEFT/RIGHT ROTATE   UP THRUST   SPACE FIRE   H HYPERSPACE", 0, 0 };
