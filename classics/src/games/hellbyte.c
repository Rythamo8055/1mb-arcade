#include "../core.h"
#include "../kits/fps_kit.h"
static void init(void) { fps_kit_init(); }
static void update(Input in, float dt) { fps_kit_update(in, dt); }
static void draw(void) { fps_kit_draw(); }
static const char *hud(void) { return fps_kit_hud(); }
const Game GAME_HELLBYTE = { "HELL BYTE", "raycast hell - find the exit",
    init, update, draw, hud, "ARROWS MOVE/TURN   SPACE FIRE   ENTER USE   H MAP   R RESTART", 0, 0 };
