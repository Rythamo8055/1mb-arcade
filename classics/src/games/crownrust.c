#include "../core.h"
#include "../kits/hero3d_kit.h"
static void init(void) { hero3d_kit_init(3); }
static void update(Input in, float dt) { hero3d_kit_update(in, dt); }
static void draw(void) { hero3d_kit_draw(); }
static const char *hud(void) { return hero3d_kit_hud(); }
const Game GAME_CROWNRUST = { "CROWN OF RUST", "third-person arena duel - break the rust-crowned mech",
    init, update, draw, hud, "ARROWS MOVE   SPACE FIRE   R RESTART", 0, 0 };
