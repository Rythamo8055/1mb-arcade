#ifndef CLASSICS_MINE_KIT_H
#define CLASSICS_MINE_KIT_H
#include "../core.h"
void mine_kit_setup(int w, int h, int mines);
void mine_kit_init(void);
void mine_kit_update(Input in, float dt);
void mine_kit_draw(void);
const char *mine_kit_hud(void);
#endif
