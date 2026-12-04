#include "../core.h"
#include "../kits/sky_kit.h"

static const SkyConfig CFG = {
    5.5f, 13.0f, 0.020f, 3.2f, 9.0f, 4.4f, 1.2f, 0.70f
};

static void init(void) { sky_kit_init(&CFG); }
static void update(Input in, float dt) { sky_kit_update(in, dt); }
static void draw(void) { sky_kit_draw(); }
static const char *hud(void) { return sky_kit_hud(); }

const Game GAME_SKYDRIFT = {
    "SKY DRIFT", "procedural sky road - jump the gaps",
    init, update, draw, hud,
    "LEFT/RIGHT STEER   SPACE JUMP   R RESTART", 960, 540
};
