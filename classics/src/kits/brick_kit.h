#ifndef CLASSICS_BRICK_KIT_H
#define CLASSICS_BRICK_KIT_H
#include "../core.h"
void brick_kit_init(void);
void brick_kit_update(Input in, float dt);
void brick_kit_draw(void);
const char *brick_kit_hud(void);
#endif
