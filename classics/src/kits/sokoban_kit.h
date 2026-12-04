#ifndef CLASSICS_SOKOBAN_KIT_H
#define CLASSICS_SOKOBAN_KIT_H
#include "../core.h"
void sokoban_kit_init(void);
void sokoban_kit_update(Input in, float dt);
void sokoban_kit_draw(void);
const char *sokoban_kit_hud(void);
#endif
