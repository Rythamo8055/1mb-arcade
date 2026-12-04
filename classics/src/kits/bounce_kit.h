#ifndef CLASSICS_BOUNCE_KIT_H
#define CLASSICS_BOUNCE_KIT_H
#include "../core.h"
void bounce_kit_init(void);
void bounce_kit_update(Input in, float dt);
void bounce_kit_draw(void);
const char *bounce_kit_hud(void);
#endif
