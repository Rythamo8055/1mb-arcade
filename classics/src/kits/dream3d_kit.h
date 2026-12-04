#ifndef CLASSICS_DREAM3D_KIT_H
#define CLASSICS_DREAM3D_KIT_H

#include "../core.h"

void dream3d_kit_init(int mode);
void dream3d_kit_update(Input in, float dt);
void dream3d_kit_draw(void);
const char *dream3d_kit_hud(void);

#endif
