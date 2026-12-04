#ifndef CLASSICS_BOOM_KIT_H
#define CLASSICS_BOOM_KIT_H
#include "../core.h"
void boom_kit_init(void);
void boom_kit_update(Input in, float dt);
void boom_kit_draw(void);
const char *boom_kit_hud(void);
#endif
