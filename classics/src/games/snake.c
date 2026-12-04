#include "../core.h"
#include "../kits/snake_kit.h"

static const SnakeConfig CFG = { 0.16f, 0.012f, 0.06f, 5 };

static void init(void) { snake_kit_init(&CFG); }
static void update(Input in, float dt) { snake_kit_update(in, dt); }
static void draw(void) { snake_kit_draw(); }
static const char *hud(void) { return snake_kit_hud(); }

const Game GAME_SNAKE = {
    "NIBBLE", "nokia snake - wall/self death - speed",
    init, update, draw, hud,
    "ARROWS / WASD TURN", 0, 0
};
