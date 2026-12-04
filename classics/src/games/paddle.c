#include "../core.h"
#include "../kits/paddle_kit.h"

static const PaddleConfig CFG = { 15.0f, 190.0f, 165.0f };

static void init(void) { paddle_kit_init(&CFG); }
static void update(Input in, float dt) { paddle_kit_update(in, dt); }
static void draw(void) { paddle_kit_draw(); }
static const char *hud(void) { return paddle_kit_hud(); }

const Game GAME_PADDLE = {
    "PADDLE DUEL", "first to 15 - angle - speed ramp",
    init, update, draw, hud,
    "P1 UP/DOWN   P2 W/S", 0, 0
};
