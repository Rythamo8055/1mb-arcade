#ifndef CLASSICS_NULLSECTOR_KIT_H
#define CLASSICS_NULLSECTOR_KIT_H

#include "../core.h"

void nullsector_kit_init(void);
void nullsector_kit_update(Input in, float dt);
void nullsector_kit_draw(void);
const char *nullsector_kit_hud(void);

#endif
