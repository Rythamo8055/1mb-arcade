#include "boom_kit.h"
#include <string.h>

#define GW 13
#define GH 9
#define CELL 24
#define OX 12
#define OY 28
#define MAXB 8
#define MAXBUG 5

typedef struct { int x, y; float t; bool alive; } Bomb;
typedef struct { int x, y; float t; bool alive; } Bug;
static unsigned char tile[GH][GW];
static Bomb bomb[MAXB];
static Bug bug[MAXBUG];
static int px, py, lives, score, level, bushes, nbombs;
static float boom_t[GH][GW], move_t, bug_t, msg_t, invuln;
static bool over, won;

static void gen_level(void) {
    memset(tile, 0, sizeof tile);
    memset(bomb, 0, sizeof bomb);
    memset(bug, 0, sizeof bug);
    memset(boom_t, 0, sizeof boom_t);
    for (int x = 0; x < GW; x++) { tile[0][x] = tile[GH - 1][x] = 1; }
    for (int y = 0; y < GH; y++) { tile[y][0] = tile[y][GW - 1] = 1; }
    for (int y = 1; y < GH - 1; y++) for (int x = 1; x < GW - 1; x++)
        if ((int)(core_rnd() % 100) < 14 + level * 3 && !(x < 3 && y < 3)) tile[y][x] = 2;
    tile[7][GW - 2] = 3;
    bushes = 0;
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if (tile[y][x] == 2) bushes++;
    px = 1; py = 1; nbombs = 0; move_t = bug_t = msg_t = invuln = 0;
    for (int i = 0; i < MAXBUG; i++) {
        bug[i].alive = true;
        for (int k = 0; k < 100; k++) {
            int x = 2 + (int)(core_rnd() % (GW - 4)), y = 2 + (int)(core_rnd() % (GH - 4));
            if (tile[y][x] == 0) { bug[i].x = x; bug[i].y = y; break; }
        }
        bug[i].t = 0.5f;
    }
}

void boom_kit_init(void) {
    lives = 3; score = 0; level = 1; over = won = false;
    gen_level();
}

static void hurt(void) {
    if (invuln > 0 || over) return;
    lives--;
    invuln = 1.6f;
    c_sfx(SFX_HIT);
    if (lives <= 0) { over = true; c_sfx(SFX_GAME_OVER); }
}

static void blow(int x, int y) {
    if (x < 0 || x >= GW || y < 0 || y >= GH) return;
    boom_t[y][x] = 0.35f;
    if (tile[y][x] == 1) return;
    if (tile[y][x] == 2) { tile[y][x] = 0; bushes--; score += 10; c_sfx(SFX_LOCK); }
    for (int i = 0; i < MAXBUG; i++) if (bug[i].alive && bug[i].x == x && bug[i].y == y) {
        bug[i].alive = false; score += 25; c_sfx(SFX_SCORE);
    }
    for (int i = 0; i < MAXB; i++) if (bomb[i].alive && bomb[i].x == x && bomb[i].y == y) bomb[i].t = 0.01f;
    if (px == x && py == y) hurt();
}

static void explode(Bomb *b) {
    b->alive = false;
    int r = 2;
    blow(b->x, b->y);
    for (int d = 0; d < 4; d++) {
        for (int k = 1; k <= r; k++) {
            int x = b->x + (d == 0 ? k : d == 1 ? -k : 0);
            int y = b->y + (d == 2 ? k : d == 3 ? -k : 0);
            if (x < 0 || x >= GW || y < 0 || y >= GH || tile[y][x] == 1) break;
            blow(x, y);
        }
    }
    c_shake(3);
    c_sfx(SFX_SCORE);
}

static void move_player(int dx, int dy) {
    if (move_t > 0) return;
    int nx = px + dx, ny = py + dy;
    if (nx < 0 || nx >= GW || ny < 0 || ny >= GH) return;
    if (tile[ny][nx] == 1 || tile[ny][nx] == 2) { c_sfx(SFX_ERROR); return; }
    if (tile[ny][nx] == 3 && bushes > 0) { msg_t = 1.2f; c_sfx(SFX_ERROR); return; }
    px = nx; py = ny; move_t = 0.09f;
    c_sfx(SFX_MOVE);
    if (tile[ny][nx] == 3) {
        score += 100; level++;
        if (level > 3) { won = true; c_sfx(SFX_LEVEL); }
        else { c_sfx(SFX_LEVEL); gen_level(); }
    }
}

void boom_kit_update(Input in, float dt) {
    if (over || won) {
        if (in.restart || in.confirm) boom_kit_init();
        return;
    }
    if (in.restart) { boom_kit_init(); return; }
    if (msg_t > 0) msg_t -= dt;
    if (move_t > 0) move_t -= dt;
    if (invuln > 0) invuln -= dt;
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if (boom_t[y][x] > 0) boom_t[y][x] -= dt;

    if (in.left_pressed) move_player(-1, 0);
    else if (in.right_pressed) move_player(1, 0);
    else if (in.up_pressed) move_player(0, -1);
    else if (in.down_pressed) move_player(0, 1);
    if (in.action || in.confirm) {
        bool exists = false;
        for (int i = 0; i < MAXB; i++) if (bomb[i].alive && bomb[i].x == px && bomb[i].y == py) exists = true;
        if (!exists && nbombs < MAXB) {
            for (int i = 0; i < MAXB; i++) if (!bomb[i].alive) {
                bomb[i] = (Bomb){ px, py, 1.6f, true };
                nbombs++; c_sfx(SFX_LOCK); break;
            }
        }
    }

    nbombs = 0;
    for (int i = 0; i < MAXB; i++) if (bomb[i].alive) {
        nbombs++;
        bomb[i].t -= dt;
        if (bomb[i].t <= 0) explode(&bomb[i]);
    }

    bug_t -= dt;
    if (bug_t <= 0) {
        bug_t = 0.55f;
        for (int i = 0; i < MAXBUG; i++) if (bug[i].alive) {
            int dx = 0, dy = 0;
            if (core_rnd() & 1) dx = (px > bug[i].x) ? 1 : -1;
            else dy = (py > bug[i].y) ? 1 : -1;
            int nx = bug[i].x + dx, ny = bug[i].y + dy;
            if (tile[ny][nx] == 0) { bug[i].x = nx; bug[i].y = ny; }
            if (bug[i].x == px && bug[i].y == py) hurt();
        }
    }
}

void boom_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_LAVENDER);
    c_rect(OX - 4, OY - 4, GW * CELL + 8, GH * CELL + 8, P_CREAM);
    c_rect_lines(OX - 4, OY - 4, GW * CELL + 8, GH * CELL + 8, 2, P_PLUM);
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) {
        float cx = OX + x * CELL, cy = OY + y * CELL;
        if (tile[y][x] == 1) {
            c_rect(cx, cy, CELL, CELL, P_PLUM2);
            c_rect(cx + 2, cy + 2, CELL - 4, CELL - 8, P_LAVENDER);
            c_rect(cx + 3, cy + 3, 4, 2, P_CREAM);
        } else {
            c_rect(cx, cy, CELL, CELL, (x + y) & 1 ? P_MINT : P_SAGE);
            if (tile[y][x] == 2) {
                c_circle(cx + CELL * 0.5f, cy + CELL * 0.7f, 10, P_SAGE);
                c_circle(cx + CELL * 0.35f, cy + CELL * 0.4f, 7, P_MINT);
                c_circle(cx + CELL * 0.65f, cy + CELL * 0.4f, 7, P_MINT);
            }
            if (tile[y][x] == 3) {
                c_rect(cx + 4, cy + 4, CELL - 8, CELL - 4, P_PLUM);
                c_rect(cx + 7, cy + 7, CELL - 14, CELL - 10, bushes ? P_ROSE : P_BUTTER);
            }
        }
        c_rect_lines(cx, cy, CELL, CELL, 1, (Color){ 61, 47, 66, 30 });
        if (boom_t[y][x] > 0) c_rect(cx + 2, cy + 2, CELL - 4, CELL - 4, (Color){ 255, 214, 145, 220 });
    }
    for (int i = 0; i < MAXBUG; i++) if (bug[i].alive) {
        float x = OX + bug[i].x * CELL + CELL * 0.5f, y = OY + bug[i].y * CELL + CELL * 0.5f;
        c_circle(x, y, 8, P_ROSE);
        c_rect(x - 5, y - 8, 2, 3, P_PLUM);
        c_rect(x + 3, y - 8, 2, 3, P_PLUM);
        c_rect(x - 3, y + 2, 6, 2, P_PLUM2);
    }
    for (int i = 0; i < MAXB; i++) if (bomb[i].alive) {
        float x = OX + bomb[i].x * CELL + CELL * 0.5f, y = OY + bomb[i].y * CELL + CELL * 0.5f;
        c_circle(x, y + 2, 9, P_PLUM);
        c_circle(x - 2, y - 1, 3, P_PLUM2);
        c_rect(x + 4, y - 11, 2, 6, P_BUTTER);
        c_circle(x + 5, y - 12, 2, P_ROSE);
    }
    if (invuln <= 0 || ((int)(invuln * 18) & 1) == 0) {
        float x = OX + px * CELL + CELL * 0.5f, y = OY + py * CELL + CELL * 0.5f;
        c_circle(x, y, 9, P_SAGE);
        c_circle(x - 3, y - 2, 2, P_CREAM);
        c_circle(x + 3, y - 2, 2, P_CREAM);
        c_rect(x - 3, y + 3, 6, 2, P_ROSE);
        c_rect(x - 9, y + 2, 3, 6, P_BUTTER);
    }

    c_rect(336, 28, 132, 216, P_CREAM);
    c_rect_lines(336, 28, 132, 216, 2, P_PLUM);
    c_text_scale("BOOM", 346, 40, 2, P_PLUM);
    c_text_scale("GARDEN", 346, 56, 2, P_ROSE);
    c_text_scale(TextFormat("LEVEL %d", level), 346, 90, 1, P_PLUM2);
    c_text_scale(TextFormat("BUSH %d", bushes), 346, 106, 1, P_PLUM2);
    c_text_scale(TextFormat("LIVES %d", lives), 346, 122, 1, P_PLUM2);
    c_text_scale("SPACE BOMB", 346, 154, 1, P_PLUM2);
    c_text_scale("ARROWS MOVE", 346, 170, 1, P_PLUM2);
    if (msg_t > 0) c_text_center("CLEAR THE BUSHES", 240, 12, 8, P_ROSE);

    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 180 });
        c_rect(120, 82, 240, 100, P_CREAM);
        c_rect_lines(120, 82, 240, 100, 3, P_PLUM);
        c_text_center(won ? "GARDEN CLEAR" : "BOOMED OUT", 240, 98, 24, won ? P_SAGE : P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), 240, 138, 8, P_PLUM);
        c_text_center("R TO PLANT AGAIN", 240, 156, 8, P_PLUM2);
    }
}

const char *boom_kit_hud(void) {
    return TextFormat("LEVEL %d   BUSHES %d   LIVES %d", level, bushes, lives);
}
