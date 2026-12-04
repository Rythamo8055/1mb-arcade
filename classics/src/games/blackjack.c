#include "../core.h"
#include "../kits/blackjack_kit.h"
static void init(void) { blackjack_kit_init(); }
static void update(Input in, float dt) { blackjack_kit_update(in, dt); }
static void draw(void) { blackjack_kit_draw(); }
static const char *hud(void) { return blackjack_kit_hud(); }
const Game GAME_BLACKJACK = { "BLACKJACK", "8 decks - dealer stands 17 - 3:2",
    init, update, draw, hud, "H HIT   S STAND   D DOUBLE   P SPLIT   ENTER DEAL", 0, 0 };
