#include "../core.h"
#include "../kits/nonogram_kit.h"
static void init(void) { nonogram_kit_init(); }
static void update(Input in, float dt) { nonogram_kit_update(in, dt); }
static void draw(void) { nonogram_kit_draw(); }
static const char *hud(void) { return nonogram_kit_hud(); }
const Game GAME_NONOGRAM = { "PIXEL NONOGRAM", "fill the picture from the clues",
    init, update, draw, hud, "LEFT FILL   RIGHT MARK X   R NEW PUZZLE", 0, 0 };
