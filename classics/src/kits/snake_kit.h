#ifndef CLASSICS_SNAKE_KIT_H
#define CLASSICS_SNAKE_KIT_H

#include "../core.h"

typedef struct {
    float base_step;
    float step_dec;
    float min_step;
    int score_per_level;
} SnakeConfig;

void snake_kit_init(const SnakeConfig *cfg);
void snake_kit_update(Input in, float dt);
void snake_kit_draw(void);
const char *snake_kit_hud(void);

#endif
