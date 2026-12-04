#ifndef CLASSICS_REVERSI_KIT_H
#define CLASSICS_REVERSI_KIT_H
#include "../core.h"
void reversi_kit_init(void);
void reversi_kit_update(Input in, float dt);
void reversi_kit_draw(void);
const char *reversi_kit_hud(void);
#endif
