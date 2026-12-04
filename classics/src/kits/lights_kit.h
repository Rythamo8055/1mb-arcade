#ifndef CLASSICS_LIGHTS_KIT_H
#define CLASSICS_LIGHTS_KIT_H
#include "../core.h"
void lights_kit_init(void);
void lights_kit_update(Input in, float dt);
void lights_kit_draw(void);
const char *lights_kit_hud(void);
#endif
