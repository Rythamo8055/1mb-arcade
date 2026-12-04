#ifndef CLASSICS_STEALTH3D_KIT_H
#define CLASSICS_STEALTH3D_KIT_H

#include "../core.h"

void stealth3d_kit_init(int mode);
void stealth3d_kit_update(Input in, float dt);
void stealth3d_kit_draw(void);
const char *stealth3d_kit_hud(void);

#endif
