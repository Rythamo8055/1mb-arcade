#ifndef CLASSICS_RHYTHM_KIT_H
#define CLASSICS_RHYTHM_KIT_H
#include "../core.h"
void rhythm_kit_init(void);
void rhythm_kit_update(Input in, float dt);
void rhythm_kit_draw(void);
const char *rhythm_kit_hud(void);
#endif
