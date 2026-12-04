#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/core.h"

void c_sfx(int id) { (void)id; }
void c_shake(float amount) { (void)amount; }
Color P_ROSE = { 244, 177, 155, 255 };
Color P_LAVENDER = { 190, 174, 221, 255 };
Color P_BUTTER = { 245, 226, 160, 255 };
static unsigned rng = 2024;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

#include "../src/kits/shmup_kit.c"

static void tick(Input in) { shmup_kit_update(in, 1.0f / 60.0f); }
static int alive_shots(void) { int n = 0; for (int i = 0; i < MAXB; i++) if (shots[i].alive) n++; return n; }
static int alive_foes(void) { int n = 0; for (int i = 0; i < MAXE; i++) if (foes[i].alive) n++; return n; }

int main(void) {
    shmup_kit_init();
    if (lives != 3 || wave != 1) { printf("FAIL: init lives=%d wave=%d\n", lives, wave); return 1; }

    Input fire = { 0 };
    fire.action_down = true;
    tick(fire);
    if (alive_shots() < 1) { printf("FAIL: no player shot\n"); return 1; }

    // Let a few enemies spawn.
    for (int i = 0; i < 120; i++) tick((Input){ 0 });
    if (alive_foes() == 0) { printf("FAIL: no enemies\n"); return 1; }
    if (wave != 1) { printf("FAIL: wave changed early %d\n", wave); return 1; }

    // A player bullet kills a one-hit enemy and awards points.
    memset(shots, 0, sizeof shots);
    for (int i = 0; i < MAXE; i++) foes[i].alive = false;
    foes[0].alive = true; foes[0].hp = 1; foes[0].x = 200; foes[0].y = 100; foes[0].type = 0;
    foes[0].vy = 0; foes[0].base = 200; foes[0].t = 0; foes[0].fire = 99;
    shots[0].alive = true; shots[0].foe = false; shots[0].x = 200; shots[0].y = 100;
    shots[0].vx = 0; shots[0].vy = 0;
    int s0 = score;
    tick((Input){ 0 });
    if (foes[0].alive) { printf("FAIL: enemy survived\n"); return 1; }
    if (score <= s0) { printf("FAIL: no kill score\n"); return 1; }

    // Enemy bullet hits the player.
    invuln = 0; lives = 3;
    memset(shots, 0, sizeof shots);
    for (int i = 0; i < MAXE; i++) foes[i].alive = false;
    shots[0].alive = true; shots[0].foe = true; shots[0].x = px; shots[0].y = py;
    shots[0].vx = 0; shots[0].vy = 0;
    tick((Input){ 0 });
    if (lives != 2) { printf("FAIL: player hit lives=%d\n", lives); return 1; }

    // A drop gives spread shot.
    invuln = 0; power = 0;
    drops[0].alive = true; drops[0].x = px; drops[0].y = py;
    tick((Input){ 0 });
    if (power <= 0) { printf("FAIL: no powerup\n"); return 1; }

    // Clearing the wave schedules the next one.
    pending = 0;
    for (int i = 0; i < MAXE; i++) foes[i].alive = false;
    wave_cd = 0;
    tick((Input){ 0 });
    shmup_kit_update((Input){ 0 }, 2.0f);
    if (wave != 2) { printf("FAIL: next wave %d\n", wave); return 1; }

    // Game over.
    shmup_kit_init();
    invuln = 0; lives = 1;
    memset(shots, 0, sizeof shots);
    for (int i = 0; i < MAXE; i++) foes[i].alive = false;
    shots[0].alive = true; shots[0].foe = true; shots[0].x = px; shots[0].y = py;
    shots[0].vx = 0; shots[0].vy = 0;
    tick((Input){ 0 });
    if (!over || lives != 0) { printf("FAIL: game over over=%d lives=%d\n", over, lives); return 1; }

    printf("PASS shmup: wave=%d score=%d power=%.1f\n", wave, score, power);
    return 0;
}
