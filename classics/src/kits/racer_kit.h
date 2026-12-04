#ifndef CLASSICS_RACER_KIT_H
#define CLASSICS_RACER_KIT_H
#include "../core.h"
void racer_kit_init(void);
void racer_kit_update(Input in, float dt);
void racer_kit_draw(void);
const char *racer_kit_hud(void);
#endif
