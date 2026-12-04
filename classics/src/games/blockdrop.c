#include "../core.h"
#include "../kits/block_kit.h"

static const BlockConfig CFG = { 0.5f, 0.80f, 0.065f, 0.08f };

static void init(void) { block_kit_init(&CFG); }
static void update(Input in, float dt) { block_kit_update(in, dt); }
static void draw(void) { block_kit_draw(); }
static const char *hud(void) { return block_kit_hud(); }

const Game GAME_BLOCKDROP = {
    "BLOCK DROP", "guideline core - 7-bag - SRS - hold",
    init, update, draw, hud,
    "LEFT/RIGHT MOVE   UP/X ROTATE   Z CCW   DOWN SOFT   SPACE HARD   C HOLD", 0, 0
};
