#ifndef CLASSICS_INVADER_KIT_H
#define CLASSICS_INVADER_KIT_H
#include "../core.h"
void invader_kit_init(void);
void invader_kit_update(Input in, float dt);
void invader_kit_draw(void);
const char *invader_kit_hud(void);
#endif
