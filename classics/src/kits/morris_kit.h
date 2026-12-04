#ifndef CLASSICS_MORRIS_KIT_H
#define CLASSICS_MORRIS_KIT_H
#include "../core.h"
void morris_kit_init(void);
void morris_kit_update(Input in, float dt);
void morris_kit_draw(void);
const char *morris_kit_hud(void);
#endif
