#include <stdio.h>
#include <math.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }
void c_shake(float amount) { (void)amount; }
static unsigned rng = 333;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

#include "../src/kits/racer_kit.c"

static void tick(Input in) { racer_kit_update(in, 1.0f / 60.0f); }

int main(void) {
    racer_kit_init();
    if (lives != 3 || speed < 100 || dist != 0) { printf("FAIL: init\n"); return 1; }

    Input up = { 0 };
    up.up = true;
    float s0 = speed;
    for (int i = 0; i < 60; i++) tick(up);
    if (speed <= s0) { printf("FAIL: accelerate %.1f -> %.1f\n", s0, speed); return 1; }

    Input left = { 0 };
    left.left = true;
    for (int i = 0; i < 200; i++) tick(left);
    float center = road_cx(dist);
    if (px < center - 135.5f) { printf("FAIL: left road clamp %.1f\n", px - center); return 1; }

    // Overtake scores.
    racer_kit_init();
    for (int i = 0; i < CARS; i++) cars[i].z = dist + 500;
    cars[0].z = dist - 10;
    cars[0].lane = 1.5f;
    cars[0].passed = false;
    tick((Input){ 0 });
    if (!cars[0].passed || score < 100) { printf("FAIL: overtake passed=%d score=%d\n", cars[0].passed, score); return 1; }

    // A car in the player's lane crashes.
    racer_kit_init();
    for (int i = 0; i < CARS; i++) cars[i].z = dist + 500;
    cars[0].z = dist;
    cars[0].lane = (px - road_cx(dist)) / 70.0f;
    cars[0].speed = 40;
    invuln = 0;
    tick((Input){ 0 });
    if (lives != 2) { printf("FAIL: crash lives=%d\n", lives); return 1; }

    // Endless: distance keeps increasing through stage milestones.
    racer_kit_init();
    dist = 1999.0f;
    speed = 120;
    for (int i = 0; i < 60; i++) tick((Input){ 0 });
    if (dist <= 1999.0f || stage() < 2) { printf("FAIL: endless dist=%.1f stage=%d\n", dist, stage()); return 1; }
    if (over) { printf("FAIL: ended during endless run\n"); return 1; }

    printf("PASS racer: speed=%.1f lives=%d score=%d dist=%.1f\n", speed, lives, score, dist);
    return 0;
}
