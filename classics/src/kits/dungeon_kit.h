#ifndef CLASSICS_DUNGEON_KIT_H
#define CLASSICS_DUNGEON_KIT_H
#include "../core.h"
void dungeon_kit_init(void);
void dungeon_kit_update(Input in, float dt);
void dungeon_kit_draw(void);
const char *dungeon_kit_hud(void);
#endif
