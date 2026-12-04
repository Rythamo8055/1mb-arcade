#ifndef CLASSICS_MEMORY_KIT_H
#define CLASSICS_MEMORY_KIT_H
#include "../core.h"
void memory_kit_init(void);
void memory_kit_update(Input in, float dt);
void memory_kit_draw(void);
const char *memory_kit_hud(void);
#endif
