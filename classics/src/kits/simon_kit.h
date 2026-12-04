#ifndef CLASSICS_SIMON_KIT_H
#define CLASSICS_SIMON_KIT_H
#include "../core.h"
void simon_kit_init(void);
void simon_kit_update(Input in, float dt);
void simon_kit_draw(void);
const char *simon_kit_hud(void);
#endif
