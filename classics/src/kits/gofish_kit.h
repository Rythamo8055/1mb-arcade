#ifndef CLASSICS_GOFISH_KIT_H
#define CLASSICS_GOFISH_KIT_H
#include "../core.h"
void gofish_kit_init(void);
void gofish_kit_update(Input in, float dt);
void gofish_kit_draw(void);
const char *gofish_kit_hud(void);
#endif
