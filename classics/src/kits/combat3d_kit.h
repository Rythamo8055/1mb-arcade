#ifndef CLASSICS_COMBAT3D_KIT_H
#define CLASSICS_COMBAT3D_KIT_H

#include "../core.h"

void combat3d_kit_init(int mode);
void combat3d_kit_update(Input in, float dt);
void combat3d_kit_draw(void);
const char *combat3d_kit_hud(void);

#endif
