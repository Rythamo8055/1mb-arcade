#include "brick_kit.h"
#include <math.h>
#include <string.h>

#define COLS 14
#define ROWS 8
#define BX 30
#define BY 44
#define BW 30
#define BH 14
#define PADDLE_Y 244.0f
#define PADDLE_W 64.0f

static unsigned char bricks[ROWS][COLS];
static float px, bx, by, vx, vy, speed;
static int score, balls, wall;
static bool serve, over, won;

static const int value[ROWS] = { 7, 7, 5, 5, 3, 3, 1, 1 };

static void reset_ball(void) {
    px = 240.0f - PADDLE_W * 0.5f;
    bx = 240.0f; by = PADDLE_Y - 8.0f;
    vx = 0; vy = 0; speed = 130.0f;
    serve = true;
}

static void new_wall(void) {
    for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) bricks[r][c] = 1;
    reset_ball();
}

void brick_kit_init(void) {
    score = 0; balls = 5; wall = 1; over = won = false;
    new_wall();
}

static void serve_ball(void) {
    float a = ((float)(core_rnd() % 100) / 100.0f - 0.5f) * 0.7f;
    vx = speed * sinf(a);
    vy = -speed * cosf(a);
    serve = false;
    c_sfx(SFX_START);
}

void brick_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm) brick_kit_init();
        return;
    }
    if (in.left) px -= 230.0f * dt;
    if (in.right) px += 230.0f * dt;
    if (px < 20) px = 20;
    if (px > SCREEN_W - 20 - PADDLE_W) px = SCREEN_W - 20 - PADDLE_W;

    if (serve) {
        bx = px + PADDLE_W * 0.5f;
        by = PADDLE_Y - 8;
        if (in.action || in.confirm) serve_ball();
        return;
    }

    bx += vx * dt; by += vy * dt;
    if (bx < 18) { bx = 18; vx = fabsf(vx); c_sfx(SFX_TICK); }
    if (bx > SCREEN_W - 18) { bx = SCREEN_W - 18; vx = -fabsf(vx); c_sfx(SFX_TICK); }
    if (by < 24) { by = 24; vy = fabsf(vy); c_sfx(SFX_TICK); }

    if (vy > 0 && by > PADDLE_Y - 5 && by < PADDLE_Y + 12 &&
        bx > px - 4 && bx < px + PADDLE_W + 4) {
        float rel = (bx - (px + PADDLE_W * 0.5f)) / (PADDLE_W * 0.5f);
        float a = rel * 0.9f;
        speed += 4.0f;
        if (speed > 260) speed = 260;
        vx = speed * sinf(a);
        vy = -speed * cosf(a);
        by = PADDLE_Y - 6;
        c_sfx(SFX_HIT);
    }

    int c = (int)((bx - BX) / BW);
    int r = (int)((by - BY) / BH);
    if (c >= 0 && c < COLS && r >= 0 && r < ROWS && bricks[r][c]) {
        bricks[r][c] = 0;
        score += value[r];
        c_sfx(SFX_SCORE);
        float cx = BX + c * BW + BW * 0.5f;
        if (fabsf(bx - cx) > BW * 0.35f) vx = -vx; else vy = -vy;
        if (score % 100 == 0) c_shake(0.4f);
        bool left = false;
        for (int y = 0; y < ROWS && !left; y++) for (int x = 0; x < COLS; x++) if (bricks[y][x]) { left = true; break; }
        if (!left) {
            wall++;
            if (wall > 2) {
                won = true;
                c_sfx(SFX_LEVEL);
            } else {
                new_wall();
                c_sfx(SFX_LEVEL);
            }
        }
    }

    if (by > SCREEN_H + 10) {
        balls--;
        c_sfx(SFX_GAME_OVER);
        if (balls <= 0) over = true;
        else reset_ball();
    }
}

void brick_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(18, 24, SCREEN_W - 36, 228, (Color){ 190, 174, 221, 80 });
    c_rect_lines(18, 24, SCREEN_W - 36, 228, 2, P_PLUM2);

    Color bcol[8] = { P_CREAM, P_MINT, P_SKY, P_PEACH, P_BUTTER, P_LAVENDER, P_ROSE, P_SAGE };
    for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) {
        if (!bricks[r][c]) continue;
        Color col = bcol[(value[r] / 2) + ((r + c) & 1)];
        c_rect(BX + c * BW + 1, BY + r * BH + 1, BW - 2, BH - 2, col);
        c_rect(BX + c * BW + 2, BY + r * BH + 2, BW - 4, 2, (Color){ 255, 248, 238, 100 });
    }

    c_rect(px, PADDLE_Y, PADDLE_W, 6, P_MINT);
    c_rect(px + 2, PADDLE_Y, PADDLE_W - 4, 2, P_CREAM);
    if (!over && !won) {
        c_circle(bx, by, 4, P_CREAM);
        c_circle(bx - 1, by - 1, 1.4f, P_BUTTER);
    }

    if (serve && !over && !won) c_text_center("SPACE TO SERVE", SCREEN_W * 0.5f, 200, 12, P_PLUM);

    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 88, 3, P_PLUM);
        c_text_center(won ? "WALLS CLEARED" : "GAME OVER", SCREEN_W * 0.5f, 100, 28, won ? P_PLUM : P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), SCREEN_W * 0.5f, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 158, 8, P_PLUM2);
    }
}

const char *brick_kit_hud(void) {
    return TextFormat("SCORE %d   BALLS %d   WALL %d", score, balls, wall);
}
