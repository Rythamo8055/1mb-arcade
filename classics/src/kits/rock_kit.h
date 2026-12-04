#ifndef CLASSICS_ROCK_KIT_H
#define CLASSICS_ROCK_KIT_H
#include "../core.h"
void rock_kit_init(void);
void rock_kit_update(Input in, float dt);
void rock_kit_draw(void);
const char *rock_kit_hud(void);
#endif
