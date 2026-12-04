#include "dungeon_kit.h"
#include <string.h>

#define GW 16
#define GH 9
#define CELL 28
#define OX 16
#define OY 9
#define MAXE 5

static unsigned char tile[GH][GW];
static int px, py, hp, floor_no, has_key, score, ne;
static bool over, won, hurt_t;
static float msg_t;
typedef struct { int x, y, hp; } Enemy;
static Enemy en[MAXE];

static void carve_room(int x, int y, int w, int h) {
    for (int yy = y; yy < y + h; yy++) for (int xx = x; xx < x + w; xx++) tile[yy][xx] = 0;
}

static void gen_floor(void) {
    memset(tile, 1, sizeof tile);
    carve_room(2, 1, 5, 3);
    carve_room(10, 1, 4, 3);
    carve_room(2, 5, 5, 3);
    carve_room(10, 5, 4, 3);
    for (int x = 4; x <= 12; x++) { tile[2][x] = 0; tile[6][x] = 0; }
    for (int y = 2; y <= 6; y++) { tile[y][4] = 0; tile[y][12] = 0; }
    tile[2][12] = 4;  // key
    tile[6][12] = 5;  // stairs
    tile[6][4] = 6;   // potion
    px = 4; py = 2; has_key = 0;
    ne = 2 + floor_no;
    if (ne > MAXE) ne = MAXE;
    for (int i = 0; i < ne; i++) {
        en[i].hp = 1 + (i == ne - 1);
        do {
            en[i].x = 10 + (int)(core_rnd() % 4);
            en[i].y = 5 + (int)(core_rnd() % 3);
        } while ((en[i].x == px && en[i].y == py) || tile[en[i].y][en[i].x] != 0);
    }
}

void dungeon_kit_init(void) {
    hp = 10; floor_no = 1; score = 0; over = won = false; msg_t = 0;
    gen_floor();
}

static void next_floor(void) {
    score += 100;
    floor_no++;
    if (floor_no > 3) { won = true; c_sfx(SFX_LEVEL); return; }
    c_sfx(SFX_LEVEL);
    gen_floor();
}

static void end_turn(void) {
    for (int i = 0; i < ne; i++) if (en[i].hp > 0) {
        int dx = px - en[i].x, dy = py - en[i].y;
        if (dx * dx + dy * dy <= 49) {
            int nx = en[i].x, ny = en[i].y;
            if (dx < 0) nx--; else if (dx > 0) nx++;
            if (ny != py && dx == 0) { if (dy < 0) ny--; else if (dy > 0) ny++; }
            if (nx == px && ny == py) { hp--; hurt_t = true; c_sfx(SFX_HIT); }
            else if (tile[ny][nx] == 0) {
                bool blocked = false;
                for (int k = 0; k < ne; k++) if (k != i && en[k].hp > 0 && en[k].x == nx && en[k].y == ny) blocked = true;
                if (!blocked) { en[i].x = nx; en[i].y = ny; }
            }
        }
    }
    if (hp <= 0) { over = true; c_sfx(SFX_GAME_OVER); }
}

static void move(int dx, int dy) {
    if (msg_t > 0) return;
    int nx = px + dx, ny = py + dy;
    if (tile[ny][nx] == 1) { c_sfx(SFX_ERROR); return; }
    for (int i = 0; i < ne; i++) if (en[i].hp > 0 && en[i].x == nx && en[i].y == ny) {
        en[i].hp--; score += 25; c_sfx(SFX_HIT);
        if (en[i].hp <= 0) c_sfx(SFX_SCORE);
        end_turn(); return;
    }
    if (tile[ny][nx] == 4) { has_key = 1; score += 50; c_sfx(SFX_COIN); tile[ny][nx] = 0; }
    if (tile[ny][nx] == 6) { hp += 4; if (hp > 10) hp = 10; tile[ny][nx] = 0; c_sfx(SFX_LEVEL); }
    px = nx; py = ny;
    c_sfx(SFX_MOVE);
    if (tile[ny][nx] == 5) {
        if (has_key) next_floor();
        else { msg_t = 1.0f; c_sfx(SFX_ERROR); }
        return;
    }
    end_turn();
}

void dungeon_kit_update(Input in, float dt) {
    if (hurt_t) hurt_t = false;
    if (msg_t > 0) msg_t -= dt;
    if (over || won) {
        if (in.restart || in.confirm) dungeon_kit_init();
        return;
    }
    if (in.restart) { dungeon_kit_init(); return; }
    if (in.left_pressed) move(-1, 0);
    else if (in.right_pressed) move(1, 0);
    else if (in.up_pressed) move(0, -1);
    else if (in.down_pressed) move(0, 1);
}

void dungeon_kit_draw(void) {
    c_rect(0, 0, SCREEN_W, SCREEN_H, P_PLUM);
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) {
        float cx = OX + x * CELL, cy = OY + y * CELL;
        if (tile[y][x] == 1) {
            c_rect(cx, cy, CELL, CELL, P_PLUM2);
            c_rect(cx + 2, cy + 2, CELL - 4, CELL - 8, (Color){ 120, 98, 126, 255 });
        } else {
            c_rect(cx, cy, CELL, CELL, (x + y) & 1 ? P_CREAM2 : P_CREAM);
            c_rect_lines(cx, cy, CELL, CELL, 1, (Color){ 61, 47, 66, 25 });
        }
        if (tile[y][x] == 4) {
            c_circle(cx + CELL * 0.5f, cy + CELL * 0.5f, 6, P_BUTTER);
            c_rect(cx + CELL * 0.5f, cy + CELL * 0.5f - 7, 2, 8, P_BUTTER);
        }
        if (tile[y][x] == 5) {
            c_rect(cx + 4, cy + 5, CELL - 8, CELL - 10, has_key ? P_MINT : P_ROSE);
            c_rect(cx + 7, cy + 8, CELL - 14, CELL - 16, P_CREAM);
        }
        if (tile[y][x] == 6) {
            c_rect(cx + CELL * 0.5f - 2, cy + 5, 4, CELL - 10, P_SAGE);
            c_rect(cx + CELL * 0.5f - 7, cy + CELL * 0.5f - 2, 14, 4, P_SAGE);
        }
    }
    for (int i = 0; i < ne; i++) if (en[i].hp > 0) {
        float x = OX + en[i].x * CELL + CELL * 0.5f, y = OY + en[i].y * CELL + CELL * 0.5f;
        c_circle(x, y, 8, P_ROSE);
        c_rect(x - 5, y - 8, 2, 3, P_PLUM);
        c_rect(x + 3, y - 8, 2, 3, P_PLUM);
        c_rect(x - 3, y + 2, 6, 2, P_PLUM2);
    }
    float x = OX + px * CELL + CELL * 0.5f, y = OY + py * CELL + CELL * 0.5f;
    c_circle(x, y, 9, hurt_t ? P_ROSE : P_SAGE);
    c_rect(x - 5, y - 3, 2, 2, P_CREAM);
    c_rect(x + 3, y - 3, 2, 2, P_CREAM);
    c_rect(x - 3, y + 3, 6, 1, P_ROSE);

    c_text_scale(TextFormat("FLOOR %d/3", floor_no), 18, 258, 1, P_CREAM);
    c_text_scale(TextFormat("HP %d", hp), 150, 258, 1, P_CREAM);
    c_text_scale(has_key ? "KEY" : "NO KEY", 240, 258, 1, has_key ? P_BUTTER : P_ROSE);
    c_text_scale(TextFormat("SCORE %d", score), 330, 258, 1, P_CREAM);
    if (msg_t > 0) c_text_center("NEED THE KEY", 240, 12, 8, P_ROSE);
    if (over || won) {
        c_rect(0, 0, SCREEN_W, SCREEN_H, (Color){ 61, 47, 66, 190 });
        c_rect(120, 82, 240, 100, P_CREAM);
        c_rect_lines(120, 82, 240, 100, 3, P_PLUM);
        c_text_center(won ? "DUNGEON CLEAR" : "DUNGEON CLAIMS YOU", 240, 98, 20,
                      won ? P_SAGE : P_ROSE);
        c_text_center(TextFormat("SCORE %d", score), 240, 138, 8, P_PLUM);
        c_text_center("R TO DELVE AGAIN", 240, 156, 8, P_PLUM2);
    }
}

const char *dungeon_kit_hud(void) {
    return TextFormat("FLOOR %d/3   HP %d   %s   SCORE %d", floor_no, hp,
                      has_key ? "KEY" : "NO KEY", score);
}
