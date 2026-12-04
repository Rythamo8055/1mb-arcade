#ifndef CLASSICS_SKY_KIT_H
#define CLASSICS_SKY_KIT_H

#include "../core.h"

typedef struct {
    float start_speed;
    float max_speed;
    float accel;
    float steer;
    float gravity;
    float jump;
    float cam_height;
    float focal;
} SkyConfig;

void sky_kit_init(const SkyConfig *cfg);
void sky_kit_preview(void);
void sky_kit_update(Input in, float dt);
void sky_kit_draw(void);
const char *sky_kit_hud(void);

#endif
