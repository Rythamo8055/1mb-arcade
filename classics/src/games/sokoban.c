#include "../core.h"
#include "../kits/sokoban_kit.h"
static void init(void) { sokoban_kit_init(); }
static void update(Input in, float dt) { sokoban_kit_update(in, dt); }
static void draw(void) { sokoban_kit_draw(); }
static const char *hud(void) { return sokoban_kit_hud(); }
const Game GAME_SOKOBAN = { "BOX PUSH", "push every crate onto a mint pad",
    init, update, draw, hud, "ARROWS MOVE   Z UNDO   R RESTART", 0, 0 };
