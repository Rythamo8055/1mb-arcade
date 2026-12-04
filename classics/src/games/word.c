#include "../core.h"
#include "../kits/word_kit.h"
static void init(void) { word_kit_init(); }
static void update(Input in, float dt) { word_kit_update(in, dt); }
static void draw(void) { word_kit_draw(); }
static const char *hud(void) { return word_kit_hud(); }
const Game GAME_WORD = { "WORD HUNT", "find six hidden words",
    init, update, draw, hud, "CLICK FIRST LETTER   CLICK LAST LETTER   R RESTART", 0, 0 };
