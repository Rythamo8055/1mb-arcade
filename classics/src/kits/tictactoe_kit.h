#ifndef CLASSICS_TICTACTOE_KIT_H
#define CLASSICS_TICTACTOE_KIT_H
#include "../core.h"
void tictactoe_kit_init(void);
void tictactoe_kit_update(Input in, float dt);
void tictactoe_kit_draw(void);
const char *tictactoe_kit_hud(void);
#endif
