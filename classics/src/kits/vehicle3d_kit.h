#ifndef CLASSICS_VEHICLE3D_KIT_H
#define CLASSICS_VEHICLE3D_KIT_H

#include "../core.h"

// mode: 0 dust run, 1 hull diver, 2 mag lev, 3 orbit scoop, 4 tower lift
void vehicle3d_kit_init(int mode);
void vehicle3d_kit_update(Input in, float dt);
void vehicle3d_kit_draw(void);
const char *vehicle3d_kit_hud(void);

#endif
