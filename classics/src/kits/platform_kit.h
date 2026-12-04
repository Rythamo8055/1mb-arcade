#ifndef CLASSICS_PLATFORM_KIT_H
#define CLASSICS_PLATFORM_KIT_H
#include "../core.h"
void platform_kit_init(void);
void platform_kit_update(Input in, float dt);
void platform_kit_draw(void);
const char *platform_kit_hud(void);
#endif
