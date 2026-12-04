#include "../core.h"
#include "../kits/cafe_kit.h"
static void init(void) { cafe_kit_init(); }
static void update(Input in, float dt) { cafe_kit_update(in, dt); }
static void draw(void) { cafe_kit_draw(); }
static const char *hud(void) { return cafe_kit_hud(); }
const Game GAME_CAFE = { "CLOUD CAFE", "match the order - serve the cloud",
    init, update, draw, hud, "1-3 ADD   0 CLEAR   LEFT/RIGHT PICK   ENTER SERVE", 0, 0 };
