#ifndef CLASSICS_DEEPSIX_KIT_H
#define CLASSICS_DEEPSIX_KIT_H

#include "../core.h"

void deepsix_kit_init(void);
void deepsix_kit_update(Input in, float dt);
void deepsix_kit_draw(void);
const char *deepsix_kit_hud(void);

#endif
