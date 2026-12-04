#ifndef CLASSICS_LUM_KIT_H
#define CLASSICS_LUM_KIT_H

#include "../core.h"

void lum_kit_init(void);
void lum_kit_update(Input in, float dt);
void lum_kit_draw(void);
const char *lum_kit_hud(void);

#endif
