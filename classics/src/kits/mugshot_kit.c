#include "mugshot_kit.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *names[6] = { "MRS. PINE", "THE TWINS", "MR. OKAFOR",
                                 "A VERY TALL DOG", "GRANDMA RUE", "YOU" };
static const char *quotes[6] = { "Surprised, polite.", "Look innocent.",
                                 "Dignified.", "Tongue out.",
                                 "Soft.", "One for the wall." };
static const int targets[6][4] = {
    { 2, 1, 0, 0 },
    { 3, 2, 4, 2 },
    { 1, 0, 1, 0 },
    { 0, 2, 3, 2 },
    { 1, 1, 2, 1 },
    { 3, 1, 4, 2 }
};

static int round_i, score, phase, matched, cur[4];
static float timer, result_t, flash, start_t, anim;
static int over, won;

static void reset_face(void) {
    cur[0] = 1; cur[1] = 1; cur[2] = 2; cur[3] = 0;
}

static void setup(void) {
    round_i = 0; score = 0; phase = 0; matched = 0;
    timer = 8.0f; result_t = 0; flash = 0; start_t = 2.8f; anim = 0;
    over = won = 0; reset_face();
}

void mugshot_kit_init(void) { setup(); }

static void snap(void) {
    matched = 0;
    for (int i = 0; i < 4; i++) if (cur[i] == targets[round_i][i]) matched++;
    score += matched * 25;
    phase = 1; result_t = 1.55f; flash = 0.28f;
    c_sfx(matched >= 3 ? SFX_LEVEL : SFX_SCORE);
}

void mugshot_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) mugshot_kit_init();
        return;
    }
    if (in.restart) { mugshot_kit_init(); return; }
    if (start_t > 0) {
        start_t -= dt;
        if (in.action || in.confirm) start_t = 0;
        return;
    }
    anim += dt;
    if (flash > 0) flash -= dt;

    if (phase == 0) {
        if (timer > 0) timer -= dt;
        if (in.left_pressed) cur[2] = (cur[2] + 4) % 5;
        if (in.right_pressed) cur[2] = (cur[2] + 1) % 5;
        if (in.up_pressed) cur[0] = (cur[0] + 1) & 3;
        if (in.down_pressed) cur[0] = (cur[0] + 3) & 3;
        if (in.one) cur[1] = (cur[1] + 1) % 3;
        if (in.two) cur[3] = (cur[3] + 1) % 3;
        if (in.action || in.confirm || timer <= 0) { timer = 0; snap(); }
    } else {
        result_t -= dt;
        if (result_t <= 0) {
            if (round_i >= 5) {
                won = score >= 350;
                over = !won;
                c_sfx(won ? SFX_LEVEL : SFX_GAME_OVER);
            } else {
                round_i++;
                timer = 8.0f;
                phase = 0;
                reset_face();
            }
        }
    }
}

static Color skin_for(int i) {
    static const Color s[6] = { { 238, 194, 164, 255 }, { 244, 214, 178, 255 },
        { 198, 146, 108, 255 }, { 226, 176, 132, 255 }, { 240, 206, 180, 255 },
        { 238, 194, 164, 255 } };
    return s[i % 6];
}
static Color hair_for(int i) {
    static const Color h[6] = { { 94, 72, 76, 255 }, { 196, 118, 120, 255 },
        { 62, 56, 66, 255 }, { 180, 144, 82, 255 }, { 174, 162, 196, 255 },
        { 94, 72, 76, 255 } };
    return h[i % 6];
}

static void face(float cx, float cy, float r, const int f[4], int who) {
    Color skin = skin_for(who), hair = hair_for(who);
    c_circle(cx, cy - r * 0.15f, r * 1.07f, hair);
    c_circle(cx, cy + r * 0.06f, r * 0.92f, skin);
    c_rect(cx - r * 0.42f, cy - r * 0.3f, r * 0.84f, r * 0.5f, skin);
    // Brows.
    float by = cy - r * 0.3f - (f[0] - 1.5f) * r * 0.055f;
    c_rect(cx - r * 0.48f, by, r * 0.32f, r * 0.055f, hair);
    c_rect(cx + r * 0.16f, by, r * 0.32f, r * 0.055f, hair);
    // Eyes.
    if (f[1] == 0) {
        c_rect(cx - r * 0.42f, cy - r * 0.08f, r * 0.26f, r * 0.045f, P_PLUM);
        c_rect(cx + r * 0.16f, cy - r * 0.08f, r * 0.26f, r * 0.045f, P_PLUM);
    } else if (f[1] == 1) {
        c_circle(cx - r * 0.28f, cy - r * 0.07f, r * 0.075f, P_PLUM);
        c_circle(cx + r * 0.28f, cy - r * 0.07f, r * 0.075f, P_PLUM);
    } else {
        c_circle(cx - r * 0.29f, cy - r * 0.07f, r * 0.13f, P_CREAM);
        c_circle(cx + r * 0.29f, cy - r * 0.07f, r * 0.13f, P_CREAM);
        c_circle(cx - r * 0.29f, cy - r * 0.07f, r * 0.055f, P_PLUM);
        c_circle(cx + r * 0.29f, cy - r * 0.07f, r * 0.055f, P_PLUM);
    }
    // Nose.
    c_rect(cx - r * 0.03f, cy + r * 0.02f, r * 0.06f, r * 0.08f, (Color){ 206, 150, 126, 255 });
    // Mouth.
    float my = cy + r * 0.34f;
    if (f[2] == 0) {
        c_line(cx - r * 0.24f, my + r * 0.04f, cx, my - r * 0.04f, P_PLUM);
        c_line(cx, my - r * 0.04f, cx + r * 0.24f, my + r * 0.04f, P_PLUM);
    } else if (f[2] == 1) {
        c_rect(cx - r * 0.22f, my, r * 0.44f, r * 0.04f, P_PLUM);
    } else if (f[2] == 2) {
        c_line(cx - r * 0.24f, my - r * 0.06f, cx, my + r * 0.04f, P_PLUM);
        c_line(cx, my + r * 0.04f, cx + r * 0.24f, my - r * 0.06f, P_PLUM);
    } else if (f[2] == 3) {
        c_circle(cx, my, r * 0.14f, P_ROSE);
        c_circle(cx, my + r * 0.03f, r * 0.08f, P_PLUM);
    } else {
        c_line(cx - r * 0.2f, my - r * 0.02f, cx + r * 0.1f, my + r * 0.02f, P_PLUM);
        c_line(cx + r * 0.1f, my + r * 0.02f, cx + r * 0.25f, my - r * 0.1f, P_PLUM);
    }
    if (f[3] > 0) {
        float cr = r * (f[3] == 2 ? 0.2f : 0.13f);
        c_circle(cx - r * 0.48f, cy + r * 0.18f, cr, (Color){ 228, 142, 150, 110 });
        c_circle(cx + r * 0.48f, cy + r * 0.18f, cr, (Color){ 228, 142, 150, 110 });
    }
}

static void draw_camera(void) {
    c_rect(206, 224, 68, 34, P_PLUM2);
    c_rect(214, 216, 52, 12, P_PLUM);
    c_circle(240, 240, 16, P_CREAM);
    c_circle(240, 240, 10, P_PLUM);
    c_circle(240, 241, 5, P_SKY);
    c_rect(210, 228, 8, 4, P_BUTTER);
    // A tiny attendant face behind the camera.
    c_circle(282, 232, 12, P_CREAM);
    c_circle(278, 230, 2, P_PLUM);
    c_circle(286, 230, 2, P_PLUM);
    c_rect(278, 236, 8, 2, P_PLUM2);
    c_rect(272, 242, 20, 12, P_MINT);
}

void mugshot_kit_draw(void) {
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, (Color){ 42, 32, 48, 255 },
                          (Color){ 76, 58, 72, 255 });
    for (int x = 0; x < 480; x += 24) c_rect(x, 30, 10, 240, (Color){ 58, 44, 62, 255 });
    c_rect(0, 30, 480, 16, P_PLUM2);
    c_rect(0, 250, 480, 20, P_PLUM);

    // Target card.
    c_rect(18, 52, 152, 178, P_CREAM);
    c_rect_lines(18, 52, 152, 178, 2, P_PLUM);
    c_rect(24, 58, 140, 30, P_PLUM);
    c_text_center_scale("TARGET", 94, 64, 2, P_BUTTER);
    face(94, 136, 39, targets[round_i], round_i);
    c_text_center_scale(names[round_i], 94, 196, 1, P_PLUM);
    c_text_center_scale(quotes[round_i], 94, 210, 1, P_PLUM2);

    // Live face.
    float bob = sinf(anim * 2.2f) * 2.0f;
    face(332, 130 + bob, 62, cur, round_i);
    c_text_center_scale("SAY CHEESE", 332, 42, 1, P_PLUM2);

    draw_camera();

    // HUD.
    c_rect(0, 0, SCREEN_W, 30, (Color){ 32, 24, 36, 242 });
    c_rect(0, 30, SCREEN_W, 2, P_PEACH);
    c_text_scale("MUGSHOT", 6, 10, 1, P_CREAM);
    c_text_scale(TextFormat("SCORE %d", score), 6, 20, 1, P_BUTTER);
    c_text_scale(TextFormat("SHOT %d/6", round_i + 1), 130, 10, 1, P_MINT);
    c_text_scale("1 EYES   2 CHEEKS", 130, 20, 1, P_PLUM2);
    c_rect(300, 10, 150, 8, (Color){ 30, 24, 34, 255 });
    c_rect(300, 10, 150 * (timer / 8.0f), 8, timer < 3 ? P_ROSE : P_BUTTER);
    c_text_scale(TextFormat("%.1f", timer), 452, 10, 1, P_CREAM);

    if (phase == 1) {
        c_rect(126, 188, 228, 46, P_CREAM);
        c_rect_lines(126, 188, 228, 46, 2, P_PLUM);
        c_text_center(TextFormat("%d/4 MATCHED", matched), 240, 198, 12,
                      matched >= 3 ? P_SAGE : P_ROSE);
        c_text_center(matched >= 3 ? "THAT'S THE ONE" : "WE'LL TRY AGAIN", 240, 220, 8, P_PLUM2);
    }
    if (flash > 0) {
        unsigned char a = (unsigned char)(flash / 0.28f * 180);
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 255, 246, 218, a });
    }
    if (start_t > 0) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 20, 14, 22, 242 });
        c_text_center("MUGSHOT", 240, 76, 42, P_PEACH);
        c_text_center("ONE GOOD PHOTO. THAT'S ALL.", 240, 122, 12, P_CREAM);
        c_text_center("Move the face. Beat the shutter.", 240, 150, 8, P_PLUM2);
        c_text_center("SPACE BEGIN", 240, 192, 8, P_BUTTER);
    }
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 12, 8, 14, 230 });
        c_rect(82, 62, 316, 146, P_CREAM);
        c_rect_lines(82, 62, 316, 146, 3, P_PLUM);
        c_text_center(won ? "IT'S A KEEPER" : "CLOSED EARLY", 240, 80, 20,
                      won ? P_SAGE : P_ROSE);
        c_text_center(won ? "You finally took a photo you like." : "The wall stays empty.",
                      240, 108, 8, P_PLUM2);
        c_text_center(TextFormat("SCORE %d/600", score), 240, 134, 8, P_PLUM);
        c_text_center("R TO REOPEN", 240, 180, 8, P_PLUM2);
    }
}

const char *mugshot_kit_hud(void) {
    return TextFormat("MUGSHOT   SCORE %d   SHOT %d/6", score, round_i + 1);
}
