#include "../core.h"
#include "../kits/shmup_kit.h"
static void init(void) { shmup_kit_init(); }
static void update(Input in, float dt) { shmup_kit_update(in, dt); }
static void draw(void) { shmup_kit_draw(); }
static const char *hud(void) { return shmup_kit_hud(); }
const Game GAME_STAR = { "STAR SWARM", "hold fire - survive the swarm",
    init, update, draw, hud, "ARROWS MOVE   SPACE FIRE   R RESTART", 0, 0 };
