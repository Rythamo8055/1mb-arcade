#include "../core.h"
#include "../kits/checkers_kit.h"
static void init(void) { checkers_kit_init(); }
static void update(Input in, float dt) { checkers_kit_update(in, dt); }
static void draw(void) { checkers_kit_draw(); }
static const char *hud(void) { return checkers_kit_hud(); }
const Game GAME_CHECKERS = { "CROWN CHASE", "checkers - captures are forced",
    init, update, draw, hud, "CLICK / P1 ARROWS+ENTER / P2 WASD+F   R RESTART", 0, 0 };
