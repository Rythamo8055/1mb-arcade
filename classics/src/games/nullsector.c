#include "../core.h"
#include "../kits/nullsector_kit.h"
static void init(void) { nullsector_kit_init(); }
static void update(Input in, float dt) { nullsector_kit_update(in, dt); }
static void draw(void) { nullsector_kit_draw(); }
static const char *hud(void) { return nullsector_kit_hud(); }
const Game GAME_NULLSECTOR = { "NULL SECTOR", "first-person arena shooter - clear five waves",
    init, update, draw, hud, "WASD MOVE   ARROWS TURN   Q/E STRAFE   SPACE FIRE   R RESTART", 0, 0 };
