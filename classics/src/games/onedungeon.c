#include "../core.h"
#include "../kits/onedungeon_kit.h"
static void init(void) { onedungeon_kit_init(); }
static void update(Input in, float dt) { onedungeon_kit_update(in, dt); }
static void draw(void) { onedungeon_kit_draw(); }
static const char *hud(void) { return onedungeon_kit_hud(); }
const Game GAME_ONEDUNGEON = { "ONE BUTTON DUNGEON", "run - jump - slash with one key",
    init, update, draw, hud, "SPACE JUMP / ATTACK   R RESTART", 0, 0 };
