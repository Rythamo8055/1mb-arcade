#include "../core.h"
#include "../kits/tower3d_kit.h"
static void init(void) { tower3d_kit_init(4); }
static void update(Input in, float dt) { tower3d_kit_update(in, dt); }
static void draw(void) { tower3d_kit_draw(); }
static const char *hud(void) { return tower3d_kit_hud(); }
const Game GAME_FOUNDRY = { "FOUNDRY", "3D conveyor sorting - six crates, three chutes, one jammer",
    init, update, draw, hud, "UP/DOWN CHUTE   SPACE PUSH   R RESTART", 0, 0 };
