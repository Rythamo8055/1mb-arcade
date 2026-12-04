#ifndef CLASSICS_GRAVITYRUN_KIT_H
#define CLASSICS_GRAVITYRUN_KIT_H

#include "../core.h"

void gravityrun_kit_init(void);
void gravityrun_kit_update(Input in, float dt);
void gravityrun_kit_draw(void);
const char *gravityrun_kit_hud(void);

#endif
