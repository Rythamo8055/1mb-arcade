#ifndef CLASSICS_BLOCK_KIT_H
#define CLASSICS_BLOCK_KIT_H

#include "../core.h"

typedef struct {
    float lock_delay;
    float base_fall;
    float fall_dec;
    float min_fall;
} BlockConfig;

void block_kit_init(const BlockConfig *cfg);
void block_kit_update(Input in, float dt);
void block_kit_draw(void);
const char *block_kit_hud(void);

#endif
