#ifndef CLASSICS_THREED_H
#define CLASSICS_THREED_H

#include "../core.h"
#include <math.h>

#define T3_PI 3.14159265f

typedef struct {
    Texture2D tex[4];
    bool ready;
} T3Pack;

static inline float t3_clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float t3_dist2(float ax, float az, float bx, float bz) {
    float dx = ax - bx, dz = az - bz; return dx * dx + dz * dz;
}
static inline float t3_angle_diff(float a, float b) {
    float d = a - b;
    while (d > T3_PI) d -= T3_PI * 2.0f;
    while (d < -T3_PI) d += T3_PI * 2.0f;
    return d;
}
static inline void t3_grid(float extent, float step, Color c) {
    for (float v = -extent; v <= extent + 0.01f; v += step) {
        DrawLine3D((Vector3){ -extent, 0.02f, v }, (Vector3){ extent, 0.02f, v }, c);
        DrawLine3D((Vector3){ v, 0.02f, -extent }, (Vector3){ v, 0.02f, extent }, c);
    }
}
static inline void t3_crosshair(Color c) {
    c_rect(SCREEN_W * 0.5f - 7, SCREEN_H * 0.5f, 5, 1, c);
    c_rect(SCREEN_W * 0.5f + 2, SCREEN_H * 0.5f, 5, 1, c);
    c_rect(SCREEN_W * 0.5f, SCREEN_H * 0.5f - 7, 1, 5, c);
    c_rect(SCREEN_W * 0.5f, SCREEN_H * 0.5f + 2, 1, 5, c);
    c_rect(SCREEN_W * 0.5f, SCREEN_H * 0.5f, 1, 1, c);
}

void t3_pack_load(T3Pack *pack, int id);
void t3_box(Texture2D tex, float x, float y, float z, float w, float h, float d,
            float uv, Color tint);
void t3_floor(Texture2D tex, float x, float z, float w, float d, float uv, Color tint);

#endif
