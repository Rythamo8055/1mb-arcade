#include "../core.h"
#include "../kits/dungeon_kit.h"
static void init(void) { dungeon_kit_init(); }
static void update(Input in, float dt) { dungeon_kit_update(in, dt); }
static void draw(void) { dungeon_kit_draw(); }
static const char *hud(void) { return dungeon_kit_hud(); }
const Game GAME_DUNGEON = { "DUNGEON BYTE", "key - stairs - three floors",
    init, update, draw, hud, "ARROWS MOVE/ATTACK   R RESTART", 0, 0 };
