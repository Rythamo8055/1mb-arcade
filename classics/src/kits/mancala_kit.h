#ifndef CLASSICS_MANCALA_KIT_H
#define CLASSICS_MANCALA_KIT_H
#include "../core.h"
void mancala_kit_init(void);
void mancala_kit_update(Input in, float dt);
void mancala_kit_draw(void);
const char *mancala_kit_hud(void);
#endif
