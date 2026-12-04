#include "paddle_kit.h"
#include <math.h>

// Paddle Duel — Atari Ultra Pong rules: first to 15, automatic serve to the
// player who lost the point, speed ramp, paddle-angle deflection.

#define COURT_L 24.0f
#define COURT_R 456.0f
#define COURT_T 38.0f
#define COURT_B 242.0f
#define PW 6.0f
#define PH 44.0f
#define PX0 32.0f
#define PX1 (COURT_R - PW - 8.0f)
#define BALL_R 4.0f
#define TRAIL 8

typedef struct { float x, y, vx, vy, life; } Spark;

static float py[2];
static float bx, by, vx, vy;
static int score[2];
static int phase;
static int server;
static int rally;
static float serve_t;
static float game_t;
static float trail[TRAIL][2];
static int trail_i;
static Spark sparks[18];
static int spark_n;

static void clear_fx(void) {
    trail_i = 0;
    for (int i = 0; i < TRAIL; i++) { trail[i][0] = (COURT_L + COURT_R) * 0.5f; trail[i][1] = (COURT_T + COURT_B) * 0.5f; }
    spark_n = 0;
}

static void spawn_sparks(float x, float y, int n) {
    for (int i = 0; i < n && spark_n < 18; i++) {
        Spark *s = &sparks[spark_n++];
        s->x = x; s->y = y;
        float a = i * 2.4f + game_t * 3.0f;
        float spd = 50.0f + (float)((i * 37) % 90);
        s->vx = cosf(a) * spd;
        s->vy = sinf(a) * spd;
        s->life = 0.18f + (i % 5) * 0.035f;
    }
}

static void update_fx(float dt) {
    for (int i = 0; i < spark_n; i++) {
        sparks[i].x += sparks[i].vx * dt;
        sparks[i].y += sparks[i].vy * dt;
        sparks[i].life -= dt;
        if (sparks[i].life <= 0) { sparks[i] = sparks[--spark_n]; i--; }
    }
}

static void serve_reset(void) {
    bx = (COURT_L + COURT_R) * 0.5f;
    by = (COURT_T + COURT_B) * 0.5f;
    vx = vy = 0;
    phase = 0;
    serve_t = 1.1f;
    rally = 0;
    clear_fx();
}

static const PaddleConfig *C;

void paddle_kit_init(const PaddleConfig *cfg) {
    C = cfg;
    py[0] = (COURT_T + COURT_B) * 0.5f - PH * 0.5f;
    py[1] = py[0];
    score[0] = score[1] = 0;
    server = (int)(core_rnd() & 1);
    game_t = 0;
    serve_reset();
}

static void launch(void) {
    float dir = server == 0 ? -1.0f : 1.0f;
    float angle = ((core_rnd() % 100) / 100.0f - 0.5f) * 0.8f;
    vx = dir * 150.0f * cosf(angle);
    vy = 150.0f * sinf(angle);
    phase = 1;
}

void paddle_kit_update(Input in, float dt) {
    game_t += dt;
    update_fx(dt);

    float sp = C->player_speed;
    if (in.up) py[0] -= sp * dt;
    if (in.down) py[0] += sp * dt;
    if (py[0] < COURT_T) py[0] = COURT_T;
    if (py[0] > COURT_B - PH) py[0] = COURT_B - PH;

    if (core_two_player()) {
        Input p2 = core_p2_input();
        if (p2.up) py[1] -= sp * dt;
        if (p2.down) py[1] += sp * dt;
    } else {
        float target = (COURT_T + COURT_B) * 0.5f - PH * 0.5f;
        if (vx > 0) target = by - PH * 0.5f + sinf(game_t * 2.1f) * 8.0f;
        float ai_sp = C->ai_speed;
        if (py[1] < target - 2) py[1] += fminf(ai_sp * dt, target - py[1]);
        else if (py[1] > target + 2) py[1] -= fminf(ai_sp * dt, py[1] - target);
    }
    if (py[1] < COURT_T) py[1] = COURT_T;
    if (py[1] > COURT_B - PH) py[1] = COURT_B - PH;

    if (phase == 0) {
        serve_t -= dt;
        if (serve_t <= 0) launch();
        return;
    }
    if (phase == 2) return;

    bx += vx * dt;
    by += vy * dt;

    trail[trail_i][0] = bx;
    trail[trail_i][1] = by;
    trail_i = (trail_i + 1) % TRAIL;

    if (by < COURT_T + BALL_R) { by = COURT_T + BALL_R; vy = fabsf(vy); c_sfx(SFX_TICK); }
    if (by > COURT_B - BALL_R) { by = COURT_B - BALL_R; vy = -fabsf(vy); c_sfx(SFX_TICK); }

    if (vx < 0 && bx <= PX0 + PW + BALL_R && bx >= PX0 - BALL_R && by >= py[0] && by <= py[0] + PH) {
        float rel = core_clamp((by - (py[0] + PH * 0.5f)) / (PH * 0.5f), -1, 1);
        float spd = sqrtf(vx * vx + vy * vy) * 1.06f;
        if (spd > 260) spd = 260;
        float ang = rel * 1.05f;
        vx = fabsf(spd * cosf(ang));
        vy = spd * sinf(ang);
        bx = PX0 + PW + BALL_R;
        rally++;
        spawn_sparks(bx, by, 5);
        c_shake(0.8f);
        c_sfx(SFX_HIT);
    }
    if (vx > 0 && bx >= PX1 - BALL_R && bx <= PX1 + PW + BALL_R && by >= py[1] && by <= py[1] + PH) {
        float rel = core_clamp((by - (py[1] + PH * 0.5f)) / (PH * 0.5f), -1, 1);
        float spd = sqrtf(vx * vx + vy * vy) * 1.06f;
        if (spd > 260) spd = 260;
        float ang = rel * 1.05f;
        vx = -fabsf(spd * cosf(ang));
        vy = spd * sinf(ang);
        bx = PX1 - BALL_R;
        rally++;
        spawn_sparks(bx, by, 5);
        c_shake(0.8f);
        c_sfx(SFX_HIT);
    }

    if (rally == 4 || rally == 8) {
        vx *= 1.14f;
        vy *= 1.14f;
    }

    int scorer = -1;
    if (bx < COURT_L - 12) scorer = 1;
    if (bx > COURT_R + 12) scorer = 0;
    if (scorer >= 0) {
        score[scorer]++;
        c_shake(2.0f);
        server = 1 - scorer;
        if (score[scorer] >= (int)C->win_score) { phase = 2; c_sfx(SFX_GAME_OVER); }
        else { c_sfx(SFX_SCORE); serve_reset(); }
    }
}

void paddle_kit_draw(void) {
    // Pastel arena: peach stands, mint court, cream lines.
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(0, 0, SCREEN_W, 34, P_PEACH);
    c_rect(0, 34, COURT_L, SCREEN_H - 34, P_PEACH);
    c_rect(COURT_R, 34, SCREEN_W - COURT_R, SCREEN_H - 34, P_PEACH);

    // Crowd pixels.
    for (int i = 0; i < 14; i++) {
        int x = 6 + i * 11;
        if (x > 160) break;
        c_rect(x, 5 + (i % 2) * 7, 5, 5, (i % 3 == 0) ? P_CREAM : (i % 3 == 1) ? P_MINT : P_BUTTER);
        c_rect(x + 1, 2 + (i % 2) * 7, 3, 3, P_CREAM);
    }
    for (int i = 0; i < 14; i++) {
        int x = 312 + i * 11;
        if (x > 468) break;
        c_rect(x, 5 + (i % 2) * 7, 5, 5, (i % 3 == 0) ? P_ROSE : (i % 3 == 1) ? P_MINT : P_CREAM);
        c_rect(x + 1, 2 + (i % 2) * 7, 3, 3, P_CREAM);
    }
    for (int i = 0; i < 20; i++) {
        int y = 44 + i * 11;
        if (y > 248) break;
        c_rect(5 + (i % 2) * 7, y, 5, 5, (i % 3 == 0) ? P_MINT : (i % 3 == 1) ? P_BUTTER : P_CREAM);
        c_rect(468 - (i % 2) * 7, y, 5, 5, (i % 3 == 0) ? P_ROSE : (i % 3 == 1) ? P_MINT : P_CREAM);
    }
    for (int i = 0; i < 22; i++) {
        int x = 8 + i * 21;
        if (x > 468) break;
        c_rect(x, 250 + (i % 2) * 7, 6, 6, (i % 3 == 0) ? P_CREAM : (i % 3 == 1) ? P_BUTTER : P_ROSE);
    }

    DrawRectangleGradientV(COURT_L, COURT_T, COURT_R - COURT_L, COURT_B - COURT_T,
                           P_MINT, P_SAGE);
    c_rect_lines(COURT_L, COURT_T, COURT_R - COURT_L, COURT_B - COURT_T, 2, P_CREAM);

    for (int x = (int)COURT_L + 24; x < COURT_R; x += 24) {
        c_line(x, COURT_T, x, COURT_B, (Color){ 250, 240, 226, 26 });
    }
    for (int y = (int)COURT_T + 24; y < COURT_B; y += 24) {
        c_line(COURT_L, y, COURT_R, y, (Color){ 250, 240, 226, 26 });
    }

    DrawCircleLines((int)((COURT_L + COURT_R) * 0.5f), (int)((COURT_T + COURT_B) * 0.5f),
                    34, (Color){ 250, 240, 226, 180 });
    for (int y = (int)COURT_T + 6; y < COURT_B; y += 12) {
        c_rect((COURT_L + COURT_R) * 0.5f - 1, y, 2, 6, (Color){ 250, 240, 226, 210 });
    }

    for (int i = 0; i < TRAIL; i++) {
        int idx = (trail_i + i) % TRAIL;
        float a = (i + 1.0f) / TRAIL;
        c_circle(trail[idx][0], trail[idx][1], 1.0f + i * 0.25f,
                 (Color){ 246, 214, 145, (unsigned char)(a * 80) });
    }

    c_rect(PX0 + 2, py[0] + 2, PW, PH, (Color){ 61, 47, 66, 45 });
    c_rect(PX1 + 2, py[1] + 2, PW, PH, (Color){ 61, 47, 66, 45 });
    c_rect(PX0, py[0], PW, PH, P_BUTTER);
    c_rect(PX1, py[1], PW, PH, P_ROSE);
    c_rect(PX0, py[0], PW, 2, (Color){ 255, 248, 238, 150 });
    c_rect(PX1, py[1], PW, 2, (Color){ 255, 248, 238, 150 });

    c_circle(bx, by, BALL_R + 3, (Color){ 246, 214, 145, 45 });
    c_circle(bx, by, BALL_R, P_CREAM);
    c_circle(bx - 1, by - 1, 1.5f, P_BUTTER);

    for (int i = 0; i < spark_n; i++) {
        unsigned char a = (unsigned char)core_clamp(sparks[i].life * 600, 30, 255);
        c_rect(sparks[i].x - 1, sparks[i].y - 1, 2, 2,
               (i & 1) ? (Color){ 246, 214, 145, a } : (Color){ 244, 177, 155, a });
    }

    c_text_center(TextFormat("%d", score[0]), SCREEN_W * 0.5f - 70, 5, 26, P_PLUM);
    c_text_center(TextFormat("%d", score[1]), SCREEN_W * 0.5f + 70, 5, 26, P_PLUM);
    c_text_center(TextFormat("FIRST TO %d", (int)C->win_score), SCREEN_W * 0.5f, 22, 8, P_PLUM2);

    if (phase == 0) {
        c_rect(SCREEN_W * 0.5f - 70, 116, 140, 38, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 70, 116, 140, 38, 2, P_PLUM);
        c_text_center("SERVING...", SCREEN_W * 0.5f, 122, 16, P_PLUM);
        c_text_center(server == 0 ? (core_two_player() ? "TO P1" : "TO PLAYER") :
                      (core_two_player() ? "TO P2" : "TO CPU"),
                      SCREEN_W * 0.5f, 142, 8, P_PLUM2);
    }
    if (phase == 2) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(SCREEN_W * 0.5f - 120, 84, 240, 92, P_CREAM);
        c_rect_lines(SCREEN_W * 0.5f - 120, 84, 240, 92, 3, P_PLUM);
        bool p1win = score[0] >= (int)C->win_score;
        c_text_center(core_two_player() ? (p1win ? "P1 WINS" : "P2 WINS") :
                      (p1win ? "YOU WIN" : "CPU WINS"), SCREEN_W * 0.5f,
                      102, 28, p1win ? P_PLUM : P_ROSE);
        c_text_center("R TO PLAY AGAIN", SCREEN_W * 0.5f, 144, 8, P_PLUM2);
    }
}

const char *paddle_kit_hud(void) {
    return core_two_player() ? TextFormat("P1 %d   P2 %d", score[0], score[1])
                             : TextFormat("YOU %d   CPU %d", score[0], score[1]);
}
