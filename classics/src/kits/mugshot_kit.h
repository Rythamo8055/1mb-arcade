#ifndef CLASSICS_MUGSHOT_KIT_H
#define CLASSICS_MUGSHOT_KIT_H

#include "../core.h"

void mugshot_kit_init(void);
void mugshot_kit_update(Input in, float dt);
void mugshot_kit_draw(void);
const char *mugshot_kit_hud(void);

#endif
