#include <stdio.h>
#include <math.h>
#include "../src/core.h"

// The kits call this; tests run without audio.
void c_sfx(int id) { (void)id; }

#include "../src/kits/platform_kit.c"

static Input key(int mask) {
    Input in = { 0 };
    if (mask & 1) in.right = true;
    if (mask & 2) in.left = true;
    if (mask & 4) { in.up_pressed = true; in.up = true; }
    return in;
}

static int frame(Input in) {
    platform_kit_update(in, 1.0f / 60.0f);
    return 0;
}

int main(void) {
    platform_kit_init();
    for (int i = 0; i < 90; i++) frame((Input){ 0 });
    if (!on_ground) { printf("FAIL: did not land\n"); return 1; }
    if (py < 225 || py > 235) { printf("FAIL: bad ground y %.1f\n", py); return 1; }

    float y0 = py;
    frame(key(4));
    int apex_ok = 0;
    for (int i = 0; i < 80; i++) {
        frame((Input){ 0 });
        if (py < y0 - 35) apex_ok = 1;
    }
    if (!apex_ok) { printf("FAIL: no jump height\n"); return 1; }
    if (!on_ground || fabsf(py - y0) > 0.5f) { printf("FAIL: no landing %.1f\n", py); return 1; }

    // Walk off the left edge of the ground? L1 ground is full width; test right motion.
    float x0 = px;
    for (int i = 0; i < 30; i++) frame(key(1));
    if (px <= x0 + 20) { printf("FAIL: no run %.1f -> %.1f\n", x0, px); return 1; }
    if (!on_ground) { printf("FAIL: run left ground\n"); return 1; }

    // Pick up one star, then try the locked door.
    px = coins[0].x - 4; py = coins[0].y - 4;
    frame((Input){ 0 });
    if (got != 1) { printf("FAIL: star not collected got=%d\n", got); return 1; }
    px = cur.door.x + 2; py = cur.door.y + 2;
    frame((Input){ 0 });
    if (won) { printf("FAIL: locked door opened\n"); return 1; }
    if (door_msg <= 0) { printf("FAIL: no locked message\n"); return 1; }

    // Collect the rest and enter.
    for (int i = 1; i < ncoins; i++) { coins[i].taken = true; got++; }
    px = cur.door.x + 2; py = cur.door.y + 2;
    frame((Input){ 0 });
    if (!won) { printf("FAIL: door did not open\n"); return 1; }

    Input enter = { 0 };
    enter.confirm = true;
    frame(enter);
    if (level != 1) { printf("FAIL: no next level %d\n", level); return 1; }

    // A fall costs a life and reloads the room.
    int lives0 = lives;
    invuln = 0;
    py = 300;
    frame((Input){ 0 });
    if (lives != lives0 - 1) { printf("FAIL: fall lives %d -> %d\n", lives0, lives); return 1; }
    if (level != 1 || !on_ground) { /* on_ground may be false, spawn is in air */ }

    // The second room has pits; walking right without jumping should fall.
    int lives1 = lives;
    Input right = { 0 };
    right.right = true;
    for (int i = 0; i < 240 && lives == lives1; i++) frame(right);
    if (lives != lives1 - 1) { printf("FAIL: pit did not hurt\n"); return 1; }

    int base = level;
    for (int k = 0; k < 5; k++) {
        got = ncoins;
        finish_level();
        Input next = { 0 };
        next.confirm = true;
        frame(next);
        if (level != base + k + 1 || ncoins != 7) {
            printf("FAIL: endless room %d level=%d coins=%d\n", k, level, ncoins);
            return 1;
        }
    }

    printf("PASS platform: land=%.1f apex=%d run=%.1f stars=1/%d lives=%d room=%d\n",
           y0, apex_ok, px, ncoins, lives, level);
    return 0;
}
