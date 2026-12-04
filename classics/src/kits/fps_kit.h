#ifndef CLASSICS_FPS_KIT_H
#define CLASSICS_FPS_KIT_H
#include "../core.h"
void fps_kit_init(void);
void fps_kit_update(Input in, float dt);
void fps_kit_draw(void);
const char *fps_kit_hud(void);
#endif
