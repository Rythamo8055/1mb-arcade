#include "stack_kit.h"

#define MAXB 18

static float bx[MAXB], bw[MAXB];
static int n, score;
static float mx, mw, mvx, cam;
static bool over, won;

static void spawn(void) {
    mw = bw[n - 1];
    bool right = n & 1;
    mx = right ? 480 - 22 - mw : 22;
    mvx = (right ? -1.0f : 1.0f) * (72.0f + n * 6.0f);
    cam = n > 5 ? (n - 5) * 18.0f : 0;
}

void stack_kit_init(void) {
    n = 1; score = 0; over = won = false;
    bx[0] = 120; bw[0] = 240;
    spawn();
}

static void drop(void) {
    float l = bx[n - 1] > mx ? bx[n - 1] : mx;
    float r = (bx[n - 1] + bw[n - 1]) < (mx + mw) ? (bx[n - 1] + bw[n - 1]) : (mx + mw);
    float ov = r - l;
    if (ov <= 0) { over = true; c_sfx(SFX_GAME_OVER); return; }
    bool perfect = (l == mx && r == mx + mw);
    bx[n] = l; bw[n] = ov;
    score += perfect ? 5 : 1;
    n++;
    c_sfx(perfect ? SFX_LEVEL : SFX_LOCK);
    if (n >= MAXB) { won = true; c_sfx(SFX_LEVEL); return; }
    spawn();
}

void stack_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm || in.action) stack_kit_init();
        return;
    }
    if (in.restart) { stack_kit_init(); return; }
    mx += mvx * dt;
    if (mx < 20) { mx = 20; mvx = -mvx; }
    if (mx + mw > 460) { mx = 460 - mw; mvx = -mvx; }
    if (in.action || in.confirm) drop();
}

static Color block_color(int i) {
    Color c[5] = { P_ROSE, P_PEACH, P_BUTTER, P_MINT, P_SKY };
    return c[i % 5];
}

void stack_kit_draw(void) {
    for (int i = 0; i < 18; i++) {
        float k = (float)i / 18.0f;
        c_rect(0, i * 15, SCREEN_W, 16,
               (Color){ (unsigned char)(190 + 40 * k), (unsigned char)(174 + 45 * k),
                        (unsigned char)(221 + 20 * k), 255 });
    }
    c_circle(400, 36, 20, P_BUTTER);
    c_rect(40, 56, 50, 8, P_CREAM);
    c_rect(52, 48, 28, 8, P_CREAM);

    // City silhouette.
    for (int i = 0; i < 11; i++) {
        int h = 30 + (i * 37) % 60;
        c_rect(i * 46, 250 - h, 38, h, (Color){ 160, 143, 190, 120 });
    }

    for (int i = 0; i < n; i++) {
        float y = 230 - i * 18 + cam;
        c_rect(bx[i] + 2, y + 3, bw[i], 16, (Color){ 61, 47, 66, 45 });
        c_rect(bx[i], y, bw[i], 16, block_color(i));
        c_rect(bx[i], y, bw[i], 3, P_CREAM);
        c_rect(bx[i] + 3, y + 4, 4, 2, (Color){ 255, 248, 238, 120 });
    }
    float cy = 230 - n * 18 + cam;
    c_rect(mx + 2, cy + 3, mw, 16, (Color){ 61, 47, 66, 45 });
    c_rect(mx, cy, mw, 16, block_color(n));
    c_rect(mx, cy, mw, 3, P_CREAM);

    c_text_center(TextFormat("%d", n), 240, 8, 24, P_PLUM);
    c_text_center("STACK", 240, 32, 8, P_PLUM2);
    if (over) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 86, 240, 92, P_CREAM);
        c_rect_lines(120, 86, 240, 92, 3, P_PLUM);
        c_text_center("TOWER FELL", 240, 102, 24, P_ROSE);
        c_text_center(TextFormat("HEIGHT %d", n), 240, 142, 12, P_PLUM);
        c_text_center("R OR SPACE TO REBUILD", 240, 158, 8, P_PLUM2);
    }
    if (won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 86, 240, 92, P_CREAM);
        c_rect_lines(120, 86, 240, 92, 3, P_PLUM);
        c_text_center("TOWER TOP", 240, 102, 24, P_SAGE);
        c_text_center(TextFormat("SCORE %d", score), 240, 142, 12, P_PLUM);
        c_text_center("SPACE TO PLAY AGAIN", 240, 158, 8, P_PLUM2);
    }
}

const char *stack_kit_hud(void) {
    return TextFormat("HEIGHT %d   SCORE %d", n - 1, score);
}
