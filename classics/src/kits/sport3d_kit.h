#ifndef CLASSICS_SPORT3D_KIT_H
#define CLASSICS_SPORT3D_KIT_H

#include "../core.h"

// mode: 0 zero-g football, 1 drone derby, 2 splash court,
//       3 ring toss, 4 bowling 3d
void sport3d_kit_init(int mode);
void sport3d_kit_update(Input in, float dt);
void sport3d_kit_draw(void);
const char *sport3d_kit_hud(void);

#endif
