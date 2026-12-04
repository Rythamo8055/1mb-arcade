#ifndef CLASSICS_DICE_KIT_H
#define CLASSICS_DICE_KIT_H
#include "../core.h"
void dice_kit_init(void);
void dice_kit_update(Input in, float dt);
void dice_kit_draw(void);
const char *dice_kit_hud(void);
#endif
