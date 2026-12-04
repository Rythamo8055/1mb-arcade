#ifndef CLASSICS_HOPPER_KIT_H
#define CLASSICS_HOPPER_KIT_H
#include "../core.h"
void hopper_kit_init(void);
void hopper_kit_update(Input in, float dt);
void hopper_kit_draw(void);
const char *hopper_kit_hud(void);
#endif
