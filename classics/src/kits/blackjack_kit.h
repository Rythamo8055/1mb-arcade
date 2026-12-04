#ifndef CLASSICS_BLACKJACK_KIT_H
#define CLASSICS_BLACKJACK_KIT_H
#include "../core.h"
void blackjack_kit_init(void);
void blackjack_kit_update(Input in, float dt);
void blackjack_kit_draw(void);
const char *blackjack_kit_hud(void);
#endif
