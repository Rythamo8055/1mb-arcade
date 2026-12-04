#ifndef CLASSICS_NONOGRAM_KIT_H
#define CLASSICS_NONOGRAM_KIT_H
#include "../core.h"
void nonogram_kit_init(void);
void nonogram_kit_update(Input in, float dt);
void nonogram_kit_draw(void);
const char *nonogram_kit_hud(void);
#endif
