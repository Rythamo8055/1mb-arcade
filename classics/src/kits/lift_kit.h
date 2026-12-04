#ifndef CLASSICS_LIFT_KIT_H
#define CLASSICS_LIFT_KIT_H
#include "../core.h"
void lift_kit_init(void);
void lift_kit_update(Input in, float dt);
void lift_kit_draw(void);
const char *lift_kit_hud(void);
#endif
