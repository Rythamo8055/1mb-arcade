#include "snake_kit.h"

// Nibble — Nokia Snake rules: grid movement, food growth, wall/self death,
// faster levels, longer snake = higher score.

#define GW 24
#define GH 16
#define CELL 14
#define OX 72
#define OY 18
#define MAXLEN (GW * GH)

typedef struct { int x, y; } P;

static P body[MAXLEN];
static int len;
static P food;
static int dx, dy, ndx, ndy;
static float step_t, step_interval;
static int score, level;
static bool dead, won;

static bool on_body(int x, int y, int count) {
    for (int i = 0; i < count; i++) if (body[i].x == x && body[i].y == y) return true;
    return false;
}

static void place_food(void) {
    for (int tries = 0; tries < 500; tries++) {
        int x = (int)(core_rnd() % GW);
        int y = (int)(core_rnd() % GH);
        if (!on_body(x, y, len)) { food.x = x; food.y = y; return; }
    }
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) {
        if (!on_body(x, y, len)) { food.x = x; food.y = y; return; }
    }
}

static const SnakeConfig *C;

void snake_kit_init(const SnakeConfig *cfg) {
    C = cfg;
    len = 3;
    body[0] = (P){ GW / 2, GH - 5 };
    body[1] = (P){ GW / 2 - 1, GH - 5 };
    body[2] = (P){ GW / 2 - 2, GH - 5 };
    dx = 1; dy = 0; ndx = 1; ndy = 0;
    step_t = 0; step_interval = C->base_step;
    score = 0; level = 1;
    dead = false; won = false;
    place_food();
}

void snake_kit_update(Input in, float dt) {
    if (dead || won) return;

    if (in.left_pressed && dx != 1) { ndx = -1; ndy = 0; }
    if (in.right_pressed && dx != -1) { ndx = 1; ndy = 0; }
    if (in.up_pressed && dy != 1) { ndx = 0; ndy = -1; }
    if (in.down_pressed && dy != -1) { ndx = 0; ndy = 1; }

    step_t += dt;
    if (step_t < step_interval) return;
    step_t -= step_interval;
    dx = ndx; dy = ndy;

    P head = { body[0].x + dx, body[0].y + dy };
    if (head.x < 0 || head.y < 0 || head.x >= GW || head.y >= GH) {
        dead = true;
        c_shake(2.2f);
        c_sfx(SFX_GAME_OVER);
        return;
    }

    bool eating = head.x == food.x && head.y == food.y;
    if (on_body(head.x, head.y, eating ? len : len - 1)) {
        dead = true;
        c_shake(2.2f);
        c_sfx(SFX_GAME_OVER);
        return;
    }

    P tail = body[len - 1];
    for (int i = len - 1; i > 0; i--) body[i] = body[i - 1];
    body[0] = head;
    if (eating) {
        if (len < MAXLEN) body[len++] = tail;
        score++;
        int old_level = level;
        level = 1 + score / C->score_per_level;
        c_sfx(SFX_COIN);
        if (level != old_level) c_sfx(SFX_LEVEL);
        step_interval = C->base_step - (level - 1) * C->step_dec;
        if (step_interval < C->min_step) step_interval = C->min_step;
        c_shake(0.55f);
        if (len >= MAXLEN) { won = true; c_sfx(SFX_GAME_OVER); return; }
        place_food();
    }
}

void snake_kit_draw(void) {
    // Pastel handheld: peach shell, cream bezel, mint LCD.
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PEACH);
    c_rect(0, 0, SCREEN_W, 8, P_LAVENDER);
    c_rect(0, SCREEN_H - 8, SCREEN_W, 8, P_LAVENDER);

    Rectangle bezel = { OX - 8, OY - 8, GW * CELL + 16, GH * CELL + 16 };
    c_rect(bezel.x + 3, bezel.y + 3, bezel.width, bezel.height, (Color){ 61, 47, 66, 45 });
    c_rect(bezel.x, bezel.y, bezel.width, bezel.height, P_CREAM);
    c_rect_lines(bezel.x, bezel.y, bezel.width, bezel.height, 2, P_PLUM);
    c_rect_lines(bezel.x + 4, bezel.y + 4, bezel.width - 8, bezel.height - 8, 1, P_PEACH);

    // Screws and a tiny speaker grille.
    for (int i = 0; i < 4; i++) {
        int sx = (i & 1) ? (int)(bezel.x + bezel.width - 8) : (int)(bezel.x + 4);
        int sy = (i & 2) ? (int)(bezel.y + bezel.height - 8) : (int)(bezel.y + 4);
        c_rect(sx, sy, 4, 4, P_PLUM2);
    }
    for (int i = 0; i < 6; i++) {
        c_rect(14 + (i % 3) * 6, 248 + (i / 3) * 6, 3, 3, P_PLUM2);
        c_rect(SCREEN_W - 32 + (i % 3) * 6, 248 + (i / 3) * 6, 3, 3, P_PLUM2);
    }

    c_rect(OX, OY, GW * CELL, GH * CELL, P_MINT);
    for (int y = 0; y < GH; y++) {
        for (int x = 0; x < GW; x++) {
            if ((x + y) & 1)
                c_rect(OX + x * CELL, OY + y * CELL, CELL, CELL,
                       (Color){ 128, 168, 146, 34 });
        }
    }
    c_rect_lines(OX, OY, GW * CELL, GH * CELL, 1, (Color){ 61, 47, 66, 100 });

    float fx = OX + food.x * CELL + CELL * 0.5f;
    float fy = OY + food.y * CELL + CELL * 0.5f;
    c_circle(fx, fy, CELL * 0.64f, (Color){ 226, 142, 150, 60 });
    c_rect(OX + food.x * CELL + 3, OY + food.y * CELL + 3, CELL - 6, CELL - 6, P_ROSE);
    c_rect(OX + food.x * CELL + 5, OY + food.y * CELL + 5, 2, 2, P_CREAM);

    for (int i = len - 1; i >= 0; i--) {
        Color col = i == 0 ? P_BUTTER : (i < 3 ? P_SAGE : (Color){ 108, 148, 126, 255 });
        c_rect(OX + body[i].x * CELL + 1, OY + body[i].y * CELL + 1, CELL - 2, CELL - 2, col);
        c_rect(OX + body[i].x * CELL + 2, OY + body[i].y * CELL + 2, CELL - 4, 1,
               (Color){ 255, 248, 238, 70 });
    }

    if (len > 0) {
        int hx = OX + body[0].x * CELL, hy = OY + body[0].y * CELL;
        int ex1, ey1, ex2, ey2;
        if (dx == 1) { ex1 = hx + CELL - 5; ey1 = hy + 4; ex2 = hx + CELL - 5; ey2 = hy + CELL - 7; }
        else if (dx == -1) { ex1 = hx + 3; ey1 = hy + 4; ex2 = hx + 3; ey2 = hy + CELL - 7; }
        else if (dy == -1) { ex1 = hx + 4; ey1 = hy + 3; ex2 = hx + CELL - 7; ey2 = hy + 3; }
        else { ex1 = hx + 4; ey1 = hy + CELL - 6; ex2 = hx + CELL - 7; ey2 = hy + CELL - 6; }
        c_rect(ex1, ey1, 2, 2, P_PLUM);
        c_rect(ex2, ey2, 2, 2, P_PLUM);
    }

    if (dead || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 88, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 88, 3, P_PLUM);
        c_text_center(won ? "BOARD FULL" : "GAME OVER", SCREEN_W * 0.5f, 100, 28,
                      won ? P_PLUM : P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), SCREEN_W * 0.5f, 140, 12, P_PLUM);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 158, 8, P_PLUM2);
    }
}

const char *snake_kit_hud(void) {
    return TextFormat("SCORE %d   LEVEL %d   LEN %d", score, level, len);
}
