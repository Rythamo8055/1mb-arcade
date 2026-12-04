#ifndef CLASSICS_CHECKERS_KIT_H
#define CLASSICS_CHECKERS_KIT_H
#include "../core.h"
void checkers_kit_init(void);
void checkers_kit_update(Input in, float dt);
void checkers_kit_draw(void);
const char *checkers_kit_hud(void);
#endif
