#include "../core.h"
#include "../kits/borrow_kit.h"
static void init(void) { borrow_kit_init(); }
static void update(Input in, float dt) { borrow_kit_update(in, dt); }
static void draw(void) { borrow_kit_draw(); }
static const char *hud(void) { return borrow_kit_hud(); }
const Game GAME_BORROW = { "MX. BORROW", "half a ghost - borrow the house - be remembered",
    init, update, draw, hud, "ARROWS MOVE   ENTER POSSESS/RELEASE   SPACE USE   R RESTART", 0, 0 };
