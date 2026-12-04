#ifndef CLASSICS_HERO3D_KIT_H
#define CLASSICS_HERO3D_KIT_H

#include "../core.h"

void hero3d_kit_init(int mode);
void hero3d_kit_update(Input in, float dt);
void hero3d_kit_draw(void);
const char *hero3d_kit_hud(void);

#endif
