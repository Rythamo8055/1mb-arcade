#include "../core.h"
#include "../kits/sudoku_kit.h"
static void init(void) { sudoku_kit_init(); }
static void update(Input in, float dt) { sudoku_kit_update(in, dt); }
static void draw(void) { sudoku_kit_draw(); }
static const char *hud(void) { return sudoku_kit_hud(); }
const Game GAME_SUDOKU = { "NUMBER GRID", "fill the grid - no repeats",
    init, update, draw, hud, "ARROWS MOVE   1-9 FILL   0 CLEAR   H HINT", 0, 0 };
