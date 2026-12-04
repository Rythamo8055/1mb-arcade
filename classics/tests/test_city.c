#include <stdio.h>
#include <math.h>
#include "../src/core.h"
void c_sfx(int id) { (void)id; }
void c_shake(float a) { (void)a; }
static unsigned rng = 5150;
unsigned core_rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
#include "../src/kits/city_kit.c"
int main(void) {
    city_kit_init();
    if (!on_foot || nb < 50 || nc < 5 || np < 5) {
        printf("FAIL: init buildings=%d cars=%d peds=%d\n", nb, nc, np);
        return 1;
    }
    if (solid_circle(px, pz, 0.7f)) { printf("FAIL: start in building\n"); return 1; }

    Input enter = { 0 };
    enter.confirm = true;
    city_kit_update(enter, 1.0f / 60.0f);
    if (on_foot || player_car < 0 || mission != 1 || wanted < 1) {
        printf("FAIL: enter car on_foot=%d car=%d mission=%d wanted=%d\n", on_foot, player_car, mission, wanted);
        return 1;
    }
    int cops = 0;
    for (int i = 0; i < nc; i++) if (cars[i].alive && cars[i].kind == C_POLICE) cops++;
    if (!cops) { printf("FAIL: no police\n"); return 1; }

    Car *c = &cars[player_car];
    c->x = safe_x; c->z = safe_z; px = safe_x; pz = safe_z;
    city_kit_update((Input){ 0 }, 1.0f / 60.0f);
    if (mission != 0 || !on_foot || cash <= 0 || wanted != 0) {
        printf("FAIL: deliver mission=%d on_foot=%d cash=%d wanted=%d\n", mission, on_foot, cash, wanted);
        return 1;
    }
    printf("PASS city: 3D steal + police + delivery, cash=%d\n", cash);
    return 0;
}
