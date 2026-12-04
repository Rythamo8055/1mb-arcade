#ifndef CLASSICS_GARDEN_KIT_H
#define CLASSICS_GARDEN_KIT_H
#include "../core.h"
void garden_kit_init(void);
void garden_kit_update(Input in, float dt);
void garden_kit_draw(void);
const char *garden_kit_hud(void);
#endif
