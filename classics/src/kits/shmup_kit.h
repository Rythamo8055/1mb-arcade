#ifndef CLASSICS_SHMUP_KIT_H
#define CLASSICS_SHMUP_KIT_H
#include "../core.h"
void shmup_kit_init(void);
void shmup_kit_update(Input in, float dt);
void shmup_kit_draw(void);
const char *shmup_kit_hud(void);
#endif
