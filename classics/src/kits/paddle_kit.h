#ifndef CLASSICS_PADDLE_KIT_H
#define CLASSICS_PADDLE_KIT_H

#include "../core.h"

typedef struct {
    float win_score;
    float player_speed;
    float ai_speed;
} PaddleConfig;

void paddle_kit_init(const PaddleConfig *cfg);
void paddle_kit_update(Input in, float dt);
void paddle_kit_draw(void);
const char *paddle_kit_hud(void);

#endif
