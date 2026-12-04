#ifndef CLASSICS_TOWER3D_KIT_H
#define CLASSICS_TOWER3D_KIT_H

#include "../core.h"

void tower3d_kit_init(int mode);
void tower3d_kit_update(Input in, float dt);
void tower3d_kit_draw(void);
const char *tower3d_kit_hud(void);

#endif
