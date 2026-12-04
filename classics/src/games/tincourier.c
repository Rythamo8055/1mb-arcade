#include "../core.h"
#include "../kits/hero3d_kit.h"
static void init(void) { hero3d_kit_init(1); }
static void update(Input in, float dt) { hero3d_kit_update(in, dt); }
static void draw(void) { hero3d_kit_draw(); }
static const char *hud(void) { return hero3d_kit_hud(); }
const Game GAME_TINCOURIER = { "TIN COURIER", "third-person rooftop delivery - three pads, one parcel at a time",
    init, update, draw, hud, "ARROWS MOVE   SPACE JUMP/GLIDE   ENTER CARRY   R RESTART", 0, 0 };
