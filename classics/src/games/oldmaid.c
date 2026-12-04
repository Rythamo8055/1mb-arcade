#include "../core.h"
#include "../kits/oldmaid_kit.h"
static void init(void) { oldmaid_kit_init(); }
static void update(Input in, float dt) { oldmaid_kit_update(in, dt); }
static void draw(void) { oldmaid_kit_draw(); }
static const char *hud(void) { return oldmaid_kit_hud(); }
const Game GAME_OLDMAID = { "OLD MAID", "draw cards - avoid the odd queen",
    init, update, draw, hud, "CLICK A CARD TO DRAW   R RESTART", 0, 0 };
