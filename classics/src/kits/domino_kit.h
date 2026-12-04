#ifndef CLASSICS_DOMINO_KIT_H
#define CLASSICS_DOMINO_KIT_H
#include "../core.h"
void domino_kit_init(void);
void domino_kit_update(Input in, float dt);
void domino_kit_draw(void);
const char *domino_kit_hud(void);
#endif
