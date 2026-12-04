#include "lift_kit.h"
#include <string.h>

#define FLOORS 6
#define CX 56
#define CW 74
#define CH 34
#define BY 218

static int floor_no, waiting[FLOORS], inside[3], ninside, score, delivered;
static float time_left, spawn_t, open_t;
static bool over, won;

static float floor_y(int f) { return BY - f * 36; }

static void spawn_waiting(void) {
    for (int i = 0; i < 30; i++) {
        int f = (int)(core_rnd() % FLOORS);
        int d = (int)(core_rnd() % FLOORS);
        if (f != d && waiting[f] < 0) { waiting[f] = d; return; }
    }
}

void lift_kit_init(void) {
    floor_no = 0; ninside = 0; score = 0; delivered = 0;
    time_left = 80; spawn_t = 1.0f; open_t = 0; over = won = false;
    for (int i = 0; i < FLOORS; i++) waiting[i] = -1;
    spawn_waiting(); spawn_waiting();
}

static void open_doors(void) {
    open_t = 0.35f;
    for (int i = 0; i < ninside; i++) if (inside[i] == floor_no) {
        for (int k = i; k < ninside - 1; k++) inside[k] = inside[k + 1];
        ninside--; i--;
        score += 15; delivered++;
        c_sfx(SFX_COIN);
    }
    if (waiting[floor_no] >= 0 && ninside < 3) {
        inside[ninside++] = waiting[floor_no];
        waiting[floor_no] = -1;
        score += 5;
        c_sfx(SFX_CONFIRM);
    }
}

void lift_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm) lift_kit_init();
        return;
    }
    if (in.restart) { lift_kit_init(); return; }
    time_left -= dt;
    if (time_left <= 0) { time_left = 0; over = true; won = delivered >= 15; c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER); return; }
    if (open_t > 0) open_t -= dt;

    if (in.up_pressed && floor_no < FLOORS - 1) { floor_no++; c_sfx(SFX_MOVE); }
    if (in.down_pressed && floor_no > 0) { floor_no--; c_sfx(SFX_MOVE); }
    if (in.action || in.confirm) open_doors();

    spawn_t -= dt;
    if (spawn_t <= 0) { spawn_waiting(); spawn_t = 3.2f; }
}

void lift_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(20, 10, 250, 250, P_CREAM);
    c_rect_lines(20, 10, 250, 250, 2, P_PLUM);
    for (int f = 0; f < FLOORS; f++) {
        float fy = floor_y(f);
        c_rect(24, fy + CH, 242, 4, P_PEACH);
        c_text_scale(TextFormat("%d", f + 1), 28, fy + 10, 1, P_PLUM2);
        if (waiting[f] >= 0) {
            c_circle(222, fy + 17, 7, P_ROSE);
            c_rect(218, fy + 25, 8, 3, P_PLUM2);
            c_text_scale(TextFormat("%d", waiting[f] + 1), 234, fy + 12, 1, P_PLUM);
        }
    }
    float ly = floor_y(floor_no);
    c_rect(CX, ly, CW, CH, P_BUTTER);
    c_rect_lines(CX, ly, CW, CH, 2, P_PLUM);
    c_rect(CX + 8, ly + 4, CW - 16, CH - 8, P_CREAM);
    if (open_t > 0) {
        c_rect(CX + 3, ly + 3, 5, CH - 6, P_PLUM2);
        c_rect(CX + CW - 8, ly + 3, 5, CH - 6, P_PLUM2);
    }
    for (int i = 0; i < ninside; i++) {
        c_circle(CX + 16 + i * 19, ly + 17, 6, i & 1 ? P_ROSE : P_MINT);
        c_text_scale(TextFormat("%d", inside[i] + 1), CX + 14 + i * 19, ly + 22, 1, P_PLUM);
    }

    c_rect(286, 18, 176, 230, P_CREAM2);
    c_rect_lines(286, 18, 176, 230, 2, P_PLUM);
    c_text_scale("ENDLESS", 296, 28, 2, P_PLUM);
    c_text_scale("LIFT", 296, 46, 2, P_ROSE);
    c_text_scale(TextFormat("FLOOR %d", floor_no + 1), 296, 80, 1, P_PLUM2);
    c_text_scale(TextFormat("INSIDE %d/3", ninside), 296, 96, 1, P_PLUM2);
    c_text_scale(TextFormat("SCORE %d", score), 296, 112, 1, P_PLUM2);
    c_text_scale(TextFormat("TIME %d", (int)time_left), 296, 128, 1, P_PLUM2);
    c_text_scale("UP/DOWN", 296, 160, 1, P_PLUM2);
    c_text_scale("SPACE OPEN", 296, 176, 1, P_PLUM2);
    c_text_scale("DELIVER TO", 296, 200, 1, P_PLUM2);
    c_text_scale("THEIR FLOOR", 296, 212, 1, P_PLUM2);

    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 82, 240, 100, P_CREAM);
        c_rect_lines(120, 82, 240, 100, 3, P_PLUM);
        c_text_center(won ? "LIFT COMPLETE" : "SHIFT OVER", 240, 98, 24, won ? P_SAGE : P_ROSE);
        c_text_center(TextFormat("DELIVERED %d", delivered), 240, 138, 8, P_PLUM);
        c_text_center("R TO START THE SHIFT", 240, 156, 8, P_PLUM2);
    }
}

const char *lift_kit_hud(void) {
    return TextFormat("FLOOR %d   INSIDE %d/3   SCORE %d   TIME %d",
                      floor_no + 1, ninside, score, (int)time_left);
}
