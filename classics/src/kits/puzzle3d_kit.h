#ifndef CLASSICS_PUZZLE3D_KIT_H
#define CLASSICS_PUZZLE3D_KIT_H

#include "../core.h"

void puzzle3d_kit_init(int mode);
void puzzle3d_kit_update(Input in, float dt);
void puzzle3d_kit_draw(void);
const char *puzzle3d_kit_hud(void);

#endif
