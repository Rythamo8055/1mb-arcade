#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif
#include "core.h"
#include "kits/sky_kit.h"
#include "kits/card_kit.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The trimmed raylib build used by the lab references this symbol from its
// patched GLFW gamepad mapping. The classic games do not use that mapping.
void lzma_unpack(const unsigned char *in, unsigned char *out, int n) {
    (void)in; (void)out; (void)n;
}

static const Game *games[] = {
    &GAME_PADDLE, &GAME_SNAKE, &GAME_BRICK, &GAME_BLOCKDROP,
    &GAME_ROCK, &GAME_INVADERS, &GAME_MERGE, &GAME_MINE,
    &GAME_BLACKJACK, &GAME_HOPPER, &GAME_GEM, &GAME_LIGHTS, &GAME_SIMON,
    &GAME_SOKOBAN, &GAME_JUMP, &GAME_STAR, &GAME_DIG, &GAME_RACER,
    &GAME_SUDOKU, &GAME_TOWER, &GAME_SKYDRIFT,
    &GAME_CHECKERS, &GAME_REVERSI, &GAME_CONNECT, &GAME_SEA, &GAME_MINEXL,
    &GAME_DICE, &GAME_WORD, &GAME_NONOGRAM, &GAME_HEARTS, &GAME_PYRAMID,
    &GAME_FISH, &GAME_STACK, &GAME_BOUNCE, &GAME_BOOM, &GAME_RHYTHM,
    &GAME_DUNGEON, &GAME_CAFE, &GAME_GARDEN, &GAME_ONEDUNGEON, &GAME_LIFT,
    &GAME_TICTACTOE, &GAME_MEMORY, &GAME_DOTS, &GAME_SNAKES, &GAME_MANCALA,
    &GAME_GOFISH, &GAME_OLDMAID, &GAME_DOMINO, &GAME_MORRIS, &GAME_HELLBYTE, &GAME_BYTECITY,
    &GAME_LUM, &GAME_BORROW, &GAME_MUGSHOT,
    &GAME_NULLSECTOR, &GAME_GRAVITYRUN, &GAME_IRONBLOOM, &GAME_DEEPSIX, &GAME_SKYLINE,
    &GAME_ASHFALL,
    &GAME_TIDEBREAK,
    &GAME_STATICSAINT,
    &GAME_GLASSWARDEN,
    &GAME_LASTLAMP,
    &GAME_MOSSKNIGHT,
    &GAME_TINCOURIER,
    &GAME_DUNETOW,
    &GAME_CROWNRUST,
    &GAME_ORCHARD9,
    &GAME_ROOM404,
    &GAME_SALTMACHINE,
    &GAME_LIGHTWELL,
    &GAME_DEEPARCHIVE,
    &GAME_TINYGIANT,
    &GAME_DUSTRUN,
    &GAME_HULLDIVER,
    &GAME_MAGLEV,
    &GAME_ORBITSCOOP,
    &GAME_TOWERLIFT,
    &GAME_NIGHTSHIFT3D,
    &GAME_HOLLOWFLOOR,
    &GAME_SIGNALLOST,
    &GAME_TENANT,
    &GAME_COLDROOM,
    &GAME_ZEROGFOOTBALL,
    &GAME_DRONEDERBY,
    &GAME_SPLASHCOURT,
    &GAME_RINGTOSS,
    &GAME_BOWLING3D,
    &GAME_ANTENNA,
    &GAME_SWARM_GARDEN,
    &GAME_BRIDGE_BUILDER,
    &GAME_SIGNAL_TOWER,
    &GAME_FOUNDRY,
    &GAME_MOTHMUSEUM,
    &GAME_PAPERMOON,
    &GAME_TAPELOOP,
    &GAME_SMALLGOD,
    &GAME_LASTWINDOW
};
static const int game_count = 100;
static int selected = 0;

static bool game_p2_support(int i) {
    return i == 0 || (i >= 21 && i <= 23) || (i >= 41 && i <= 49);
}

static bool game_ptr_p2(const Game *g) {
    for (int i = 0; i < game_count; i++) if (games[i] == g) return game_p2_support(i);
    return false;
}
static int mode = 0; // 0 menu, 1 game
static bool fit_mode = true;
static Shader crt;
static bool crt_ok;
static float toast_t;
static char toast_msg[40];
static RenderTexture2D sky_preview;
static bool sky_preview_ok;

static const char *CRT_VS =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "out vec2 fragTexCoord;\n"
    "uniform mat4 mvp;\n"
    "void main() {\n"
    "  fragTexCoord = vertexTexCoord;\n"
    "  gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char *CRT_FS =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "void main() {\n"
    "  vec2 p = fragTexCoord - 0.5;\n"
    "  vec2 uv = 0.5 + p * (1.0 + 0.014 * dot(p, p));\n"
    "  vec2 ca = p * 0.0010;\n"
    "  vec3 c;\n"
    "  c.r = texture(texture0, clamp(uv + ca, 0.0, 1.0)).r;\n"
    "  c.g = texture(texture0, clamp(uv, 0.0, 1.0)).g;\n"
    "  c.b = texture(texture0, clamp(uv - ca, 0.0, 1.0)).b;\n"
    "  float scan = 0.975 + 0.025 * sin(gl_FragCoord.y * 2.1);\n"
    "  float vig = smoothstep(0.92, 0.28, length(p));\n"
    "  c *= scan * mix(0.84, 1.0, vig);\n"
    "  finalColor = vec4(c, 1.0);\n"
    "}\n";

// ---------------------------------------------------------------------------
// Pastel pixel helpers
// ---------------------------------------------------------------------------

static Color lerp_color(Color a, Color b, float t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    return (Color){
        (unsigned char)(a.r + (b.r - a.r) * t),
        (unsigned char)(a.g + (b.g - a.g) * t),
        (unsigned char)(a.b + (b.b - a.b) * t),
        255
    };
}

static void pixel_panel(Rectangle r, Color fill, Color border, float unit) {
    unit = fmaxf(1.0f, unit);
    DrawRectangle((int)(r.x + unit), (int)(r.y + unit), (int)r.width, (int)r.height,
                  (Color){ 61, 47, 66, 52 });
    DrawRectangle((int)r.x, (int)r.y, (int)r.width, (int)r.height, fill);
    DrawRectangleLinesEx(r, unit, border);
    DrawRectangle((int)(r.x + unit), (int)(r.y + unit), (int)(r.width - 2 * unit),
                  (int)unit, (Color){ 255, 255, 255, 34 });
}

static void pixel_circle(float cx, float cy, float r, float step, Color c) {
    step = fmaxf(2.0f, step);
    for (float y = -r; y <= r; y += step) {
        float w = sqrtf(fmaxf(0.0f, r * r - y * y));
        DrawRectangle((int)(cx - w), (int)(cy + y), (int)(w * 2.0f), (int)step, c);
    }
}

static void pixel_cloud(float x, float y, float u, Color c) {
    DrawRectangle((int)x, (int)(y + u), (int)(u * 12), (int)(u * 3), c);
    DrawRectangle((int)(x + u * 2), (int)y, (int)(u * 6), (int)(u * 3), c);
    DrawRectangle((int)(x + u * 7), (int)(y + u * 0.6f), (int)(u * 4), (int)(u * 2.4f), c);
    DrawRectangle((int)(x + u * 9), (int)(y + u * 1.6f), (int)(u * 3), (int)(u * 1.4f), c);
}

static void text_px(const char *s, float x, float y, int scale, Color c) {
    c_text_scale(s, x, y, scale, c);
}

static void text_px_right(const char *s, float right, float y, int scale, Color c) {
    c_text_scale(s, right - c_text_width(s, scale), y, scale, c);
}

// ---------------------------------------------------------------------------
// Menu layout: a pastel arcade room, a tall selection board, a CRT preview.
// No cards, no rounded panels, no web layout.
// ---------------------------------------------------------------------------

typedef struct {
    Rectangle board;
    Rectangle rows[7];
    Rectangle frame;
    Rectangle screen;
    float s;
    int u;
    float ox, oy;
} MenuLayout;

static MenuLayout menu_layout(void) {
    int rw = GetScreenWidth(), rh = GetScreenHeight();
    float s = (float)rh / 720.0f;
    if (s < 0.62f) s = 0.62f;
    float cw = fminf((float)rw, 1600.0f * s);
    float ox = ((float)rw - cw) * 0.5f;
    float oy = ((float)rh - 720.0f * s) * 0.5f;
    int u = (int)(3.0f * s + 0.5f);
    if (u < 2) u = 2;

    MenuLayout l = { 0 };
    l.s = s; l.u = u; l.ox = ox; l.oy = oy;
    l.board = (Rectangle){ ox + 56.0f * s, oy + 128.0f * s, 400.0f * s, 520.0f * s };
    l.rows[0] = (Rectangle){ l.board.x + 20.0f * s, l.board.y + 76.0f * s,
                             l.board.width - 40.0f * s, 50.0f * s };
    for (int i = 1; i < 7; i++) {
        l.rows[i] = l.rows[0];
        l.rows[i].y += i * (50.0f + 4.0f) * s;
    }
    l.frame = (Rectangle){ ox + 500.0f * s, oy + 150.0f * s, 724.0f * s, 410.0f * s };
    l.screen = (Rectangle){ l.frame.x + 22.0f * s, l.frame.y + 22.0f * s,
                            l.frame.width - 44.0f * s, l.frame.height - 44.0f * s };
    return l;
}

static int menu_hit(Vector2 m, const MenuLayout *l) {
    int page = selected / 7;
    for (int i = 0; i < 7; i++) {
        int idx = page * 7 + i;
        if (idx >= game_count) break;
        if (CheckCollisionPointRec(m, l->rows[i])) return idx;
    }
    return -1;
}

static void draw_menu_background(const MenuLayout *l, float t) {
    int rw = GetScreenWidth(), rh = GetScreenHeight();
    float s = l->s;
    float floor_y = l->oy + 500.0f * s;

    // Banded pastel sunset. Hard bands keep the pixel-art texture.
    const int bands = 30;
    for (int i = 0; i < bands; i++) {
        float k = (float)i / (float)bands;
        Color c;
        if (k < 0.52f) c = lerp_color(P_LAVENDER, P_PEACH, k / 0.52f);
        else c = lerp_color(P_PEACH, P_CREAM, (k - 0.52f) / 0.48f);
        float y0 = l->oy + (floor_y - l->oy) * k;
        float y1 = l->oy + (floor_y - l->oy) * (k + 1.0f / bands) + 1.0f;
        DrawRectangle(0, (int)y0, rw, (int)(y1 - y0), c);
    }

    // Sun and clouds.
    float sun_x = l->ox + l->board.width + 680.0f * s;
    float sun_y = l->oy + 130.0f * s;
    pixel_circle(sun_x, sun_y, 58.0f * s, 7.0f * s, P_BUTTER);
    pixel_circle(sun_x - 12.0f * s, sun_y - 14.0f * s, 18.0f * s, 7.0f * s,
                 (Color){ 255, 235, 185, 255 });

    float cloud_speed = 10.0f * s;
    pixel_cloud(fmodf(120.0f * s + t * cloud_speed, rw + 200.0f * s) - 100.0f * s,
                l->oy + 86.0f * s, 5.0f * s, (Color){ 255, 248, 238, 225 });
    pixel_cloud(fmodf(520.0f * s + t * cloud_speed * 0.7f, rw + 300.0f * s) - 150.0f * s,
                l->oy + 150.0f * s, 4.0f * s, (Color){ 255, 248, 238, 200 });
    pixel_cloud(fmodf(880.0f * s + t * cloud_speed * 0.45f, rw + 260.0f * s) - 130.0f * s,
                l->oy + 58.0f * s, 3.5f * s, (Color){ 255, 248, 238, 190 });

    // Two stepped hills.
    float step = fmaxf(6.0f, 10.0f * s);
    for (float x = 0; x < rw; x += step) {
        float h = 58.0f * s + 28.0f * s * sinf(x * 0.0045f + 1.2f)
                  + 12.0f * s * sinf(x * 0.012f);
        DrawRectangle((int)x, (int)(floor_y - h), (int)(step + 1), (int)h, P_SAGE);
    }
    for (float x = 0; x < rw; x += step) {
        float h = 30.0f * s + 18.0f * s * sinf(x * 0.007f + 3.0f);
        DrawRectangle((int)x, (int)(floor_y - h), (int)(step + 1), (int)h, P_MINT);
    }

    // Checkerboard floor.
    float tile = 40.0f * s;
    for (int yy = 0; yy < rh; yy += (int)tile) {
        for (int xx = 0; xx < rw; xx += (int)tile) {
            float fy = floor_y + yy;
            if (fy >= rh) continue;
            int on = ((xx / (int)tile) + (yy / (int)tile)) & 1;
            Color c = on ? P_CREAM : P_CREAM2;
            DrawRectangle(xx, (int)fy, (int)(tile + 1), (int)(tile + 1), c);
        }
    }

    // A few pixel flowers on the floor edge.
    for (int i = 0; i < 7; i++) {
        float fx = l->ox + (60.0f + i * 150.0f) * s;
        float fy = floor_y + (34.0f + (i % 3) * 30.0f) * s;
        DrawRectangle((int)fx, (int)(fy + 6 * s), (int)(2 * s), (int)(10 * s), P_SAGE);
        DrawRectangle((int)(fx - 4 * s), (int)fy, (int)(10 * s), (int)(6 * s),
                      i & 1 ? P_PEACH : P_BUTTER);
    }
}

static void draw_menu_plaque(const MenuLayout *l) {
    float s = l->s;
    int u = l->u;
    Rectangle plate = { l->ox + 56.0f * s, l->oy + 28.0f * s, 520.0f * s, 96.0f * s };
    pixel_panel(plate, P_CREAM, P_PLUM, 3.0f * s);

    text_px("CLASSIC LAB / 01", plate.x + 22.0f * s, plate.y + 8.0f * s,
            u - 1 > 0 ? u - 1 : 1, P_PLUM2);

    int logo = u * 2 - 1;
    const char *a = "1MB";
    const char *b = " ARCADE";
    float lx = plate.x + 22.0f * s;
    float ly = plate.y + 26.0f * s;
    text_px(a, lx, ly, logo, P_ROSE);
    text_px(b, lx + c_text_width(a, logo), ly, logo, P_PLUM);

    // Screws.
    DrawRectangle((int)(plate.x + 8 * s), (int)(plate.y + 8 * s), (int)(4 * s),
                  (int)(4 * s), P_PLUM2);
    DrawRectangle((int)(plate.x + plate.width - 12 * s), (int)(plate.y + 8 * s),
                  (int)(4 * s), (int)(4 * s), P_PLUM2);
}

static void draw_icon(int i, Rectangle r, int u) {
    (void)u;
    float k = fminf(r.width, r.height) / 48.0f;
    DrawRectangle((int)r.x, (int)r.y, (int)r.width, (int)r.height, P_PLUM);
    DrawRectangleLinesEx(r, fmaxf(1.0f, 2.0f * k), P_PLUM2);

    if (i == 0) {
        c_line(r.x + r.width * 0.5f, r.y + 8 * k, r.x + r.width * 0.5f, r.y + r.height - 8 * k,
               (Color){ 250, 240, 226, 40 });
        DrawRectangle((int)(r.x + 8 * k), (int)(r.y + 13 * k), (int)(3 * k), (int)(22 * k), P_MINT);
        DrawRectangle((int)(r.x + r.width - 11 * k), (int)(r.y + 17 * k), (int)(3 * k),
                      (int)(14 * k), P_PEACH);
        DrawCircleV((Vector2){ r.x + r.width * 0.56f, r.y + r.height * 0.46f }, 2.6f * k, P_BUTTER);
    } else if (i == 1) {
        for (int j = 0; j < 4; j++) {
            DrawRectangle((int)(r.x + (9 + j * 6) * k), (int)(r.y + 27 * k), (int)(5 * k), (int)(5 * k),
                          j == 3 ? P_BUTTER : P_SAGE);
            DrawRectangle((int)(r.x + (9 + j * 6) * k), (int)(r.y + 21 * k), (int)(5 * k), (int)(5 * k),
                          j == 3 ? P_BUTTER : P_SAGE);
        }
        DrawRectangle((int)(r.x + 33 * k), (int)(r.y + 12 * k), (int)(4 * k), (int)(4 * k), P_ROSE);
    } else if (i == 2) {
        for (int y = 0; y < 4; y++) for (int x = 0; x < 6; x++)
            DrawRectangle((int)(r.x + (7 + x * 6) * k), (int)(r.y + (8 + y * 5) * k),
                          (int)(5 * k), (int)(4 * k), (x + y) & 1 ? P_PEACH : P_MINT);
        DrawRectangle((int)(r.x + 18 * k), (int)(r.y + 37 * k), (int)(12 * k), (int)(3 * k), P_CREAM);
        DrawCircleV((Vector2){ r.x + 24 * k, r.y + 33 * k }, 2.2f * k, P_BUTTER);
    } else if (i == 3) {
        for (int y = 0; y < 2; y++) for (int x = 0; x < 3; x++)
            DrawRectangle((int)(r.x + (10 + x * 7) * k), (int)(r.y + (18 + y * 7) * k),
                          (int)(6 * k), (int)(6 * k), (x + y) & 1 ? P_MINT : P_BUTTER);
        DrawRectangle((int)(r.x + 17 * k), (int)(r.y + 8 * k), (int)(6 * k), (int)(6 * k), P_LAVENDER);
    } else if (i == 4) {
        DrawCircleLines((int)(r.x + 16 * k), (int)(r.y + 16 * k), 8 * k, P_MINT);
        DrawCircleLines((int)(r.x + 33 * k), (int)(r.y + 28 * k), 11 * k, P_SKY);
        DrawCircleLines((int)(r.x + 27 * k), (int)(r.y + 10 * k), 5 * k, P_PEACH);
        DrawTriangle((Vector2){ r.x + 22 * k, r.y + 34 * k }, (Vector2){ r.x + 28 * k, r.y + 43 * k },
                     (Vector2){ r.x + 31 * k, r.y + 33 * k }, P_CREAM);
    } else if (i == 5) {
        for (int y = 0; y < 3; y++) for (int x = 0; x < 4; x++)
            DrawRectangle((int)(r.x + (6 + x * 9) * k), (int)(r.y + (7 + y * 7) * k),
                          (int)(7 * k), (int)(5 * k), y == 0 ? P_ROSE : P_MINT);
        DrawRectangle((int)(r.x + 18 * k), (int)(r.y + 39 * k), (int)(12 * k), (int)(3 * k), P_CREAM);
    } else if (i == 6) {
        Color c[4] = { P_CREAM, P_BUTTER, P_PEACH, P_ROSE };
        for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++)
            DrawRectangle((int)(r.x + (9 + x * 16) * k), (int)(r.y + (8 + y * 16) * k),
                          (int)(14 * k), (int)(14 * k), c[y * 2 + x]);
    } else if (i == 7) {
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++)
            DrawRectangle((int)(r.x + (5 + x * 10) * k), (int)(r.y + (5 + y * 10) * k),
                          (int)(9 * k), (int)(9 * k), (x + y) & 1 ? P_MINT : P_SKY);
        c_text_center_scale("F", r.x + 34 * k, r.y + 8 * k, 1, P_ROSE);
    } else if (i == 8) {
        DrawRectangle((int)(r.x + 8 * k), (int)(r.y + 10 * k), (int)(14 * k), (int)(24 * k), P_CREAM);
        DrawRectangle((int)(r.x + 25 * k), (int)(r.y + 14 * k), (int)(14 * k), (int)(24 * k), P_PEACH);
        c_text_scale("A", r.x + 11 * k, r.y + 13 * k, 2, P_ROSE);
        c_text_scale("K", r.x + 28 * k, r.y + 17 * k, 2, P_PLUM);
    } else if (i == 9) {
        DrawRectangle((int)r.x, (int)(r.y + 10 * k), (int)r.width, (int)(10 * k), P_SKY);
        DrawRectangle((int)r.x, (int)(r.y + 24 * k), (int)r.width, (int)(10 * k), P_PLUM);
        c_rect(r.x + 20 * k, r.y + 28 * k, 7 * k, 7 * k, P_MINT);
        c_rect(r.x + 21 * k, r.y + 29 * k, 2 * k, 2 * k, P_CREAM);
        c_rect(r.x + 24 * k, r.y + 29 * k, 2 * k, 2 * k, P_CREAM);
    } else if (i == 10) {
        Color gc[4] = { P_MINT, P_PEACH, P_BUTTER, P_SKY };
        for (int y = 0; y < 3; y++) for (int x = 0; x < 3; x++)
            DrawRectangle((int)(r.x + (7 + x * 12) * k), (int)(r.y + (7 + y * 12) * k),
                          (int)(10 * k), (int)(10 * k), gc[(x + y) & 3]);
        DrawRectangleLinesEx((Rectangle){ r.x + 12 * k, r.y + 12 * k, 25 * k, 25 * k },
                             1.0f * k, P_ROSE);
    } else if (i == 11) {
        for (int y = 0; y < 3; y++) for (int x = 0; x < 3; x++) {
            bool lit = (x * 3 + y * 5) % 7 < 3;
            DrawRectangle((int)(r.x + (8 + x * 11) * k), (int)(r.y + (8 + y * 11) * k),
                          (int)(9 * k), (int)(9 * k), lit ? P_BUTTER : P_PLUM2);
        }
        DrawRectangleLinesEx((Rectangle){ r.x + 17 * k, r.y + 17 * k, 12 * k, 12 * k },
                             1.0f * k, P_ROSE);
    } else if (i == 12) {
        Color sc[4] = { P_MINT, P_PEACH, P_BUTTER, P_SKY };
        for (int q = 0; q < 4; q++) {
            float qx = r.x + (7 + (q & 1) * 18) * k;
            float qy = r.y + (7 + (q >> 1) * 18) * k;
            DrawRectangle((int)qx, (int)qy, (int)(15 * k), (int)(15 * k), sc[q]);
        }
        DrawRectangle((int)(r.x + 16 * k), (int)(r.y + 16 * k), (int)(16 * k), (int)(16 * k), P_PLUM);
    } else if (i == 13) {
        DrawRectangle((int)(r.x + 7 * k), (int)(r.y + 7 * k), (int)(34 * k), (int)(34 * k), P_LAVENDER);
        for (int y = 0; y < 3; y++) for (int x = 0; x < 3; x++)
            DrawRectangle((int)(r.x + (10 + x * 10) * k), (int)(r.y + (10 + y * 10) * k),
                          (int)(8 * k), (int)(8 * k), (x + y) & 1 ? P_CREAM2 : P_CREAM);
        c_circle(r.x + 19 * k, r.y + 19 * k, 3.0f * k, P_MINT);
        DrawRectangle((int)(r.x + 24 * k), (int)(r.y + 24 * k), (int)(9 * k), (int)(9 * k), P_PEACH);
        DrawRectangleLines((int)(r.x + 24 * k), (int)(r.y + 24 * k), (int)(9 * k), (int)(9 * k), P_PLUM);
    } else if (i == 14) {
        DrawRectangle((int)(r.x + 5 * k), (int)(r.y + 30 * k), (int)(38 * k), (int)(8 * k), P_LAVENDER);
        DrawRectangle((int)(r.x + 5 * k), (int)(r.y + 30 * k), (int)(38 * k), (int)(2 * k), P_CREAM);
        DrawRectangle((int)(r.x + 16 * k), (int)(r.y + 19 * k), (int)(8 * k), (int)(11 * k), P_SAGE);
        DrawRectangle((int)(r.x + 18 * k), (int)(r.y + 21 * k), (int)(2 * k), (int)(2 * k), P_CREAM);
        DrawRectangle((int)(r.x + 22 * k), (int)(r.y + 21 * k), (int)(2 * k), (int)(2 * k), P_CREAM);
        c_circle(r.x + 31 * k, r.y + 12 * k, 4 * k, P_BUTTER);
        c_circle(r.x + 31 * k, r.y + 12 * k, 2 * k, P_CREAM);
    } else if (i == 15) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 34 * k, 34 * k, P_PLUM);
        for (int j = 0; j < 7; j++)
            c_rect(r.x + (7 + (j * 13) % 32) * k, r.y + (7 + (j * 9) % 30) * k, 1 * k, 1 * k, P_CREAM);
        c_rect(r.x + 18 * k, r.y + 33 * k, 6 * k, 7 * k, P_SAGE);
        c_rect(r.x + 20 * k, r.y + 39 * k, 2 * k, 3 * k, P_BUTTER);
        DrawPoly((Vector2){ r.x + 26 * k, r.y + 14 * k }, 4, 4 * k, 45, P_ROSE);
        c_rect(r.x + 24 * k, r.y + 12 * k, 1 * k, 5 * k, P_CREAM);
    } else if (i == 16) {
        c_rect(r.x + 6 * k, r.y + 6 * k, (int)(36 * k), (int)(36 * k), P_PEACH);
        for (int yy = 0; yy < 3; yy++) for (int xx = 0; xx < 3; xx++)
            c_rect(r.x + (10 + xx * 10) * k, r.y + (10 + yy * 10) * k, (int)(8 * k), (int)(8 * k),
                   (xx + yy) & 1 ? P_PEACH : (Color){ 244, 177, 155, 255 });
        c_rect(r.x + 14 * k, r.y + 14 * k, (int)(8 * k), (int)(8 * k), P_PLUM2);
        c_rect(r.x + 15 * k, r.y + 15 * k, (int)(6 * k), (int)(4 * k), P_LAVENDER);
        c_circle(r.x + 30 * k, r.y + 30 * k, 4 * k, P_MINT);
        c_rect(r.x + 21 * k, r.y + 21 * k, (int)(6 * k), (int)(8 * k), P_SAGE);
    } else if (i == 17) {
        c_rect(r.x + 4 * k, r.y + 4 * k, (int)(40 * k), (int)(40 * k), P_MINT);
        c_rect(r.x + 12 * k, r.y + 4 * k, (int)(24 * k), (int)(40 * k), P_PLUM2);
        c_rect(r.x + 12 * k, r.y + 4 * k, (int)(2 * k), (int)(40 * k), P_CREAM);
        c_rect(r.x + 34 * k, r.y + 4 * k, (int)(2 * k), (int)(40 * k), P_CREAM);
        for (int j = 0; j < 3; j++) c_rect(r.x + 23 * k, r.y + (9 + j * 12) * k, (int)(2 * k), (int)(6 * k), P_BUTTER);
        c_rect(r.x + 17 * k, r.y + 27 * k, (int)(9 * k), (int)(14 * k), P_ROSE);
        c_rect(r.x + 19 * k, r.y + 29 * k, (int)(5 * k), (int)(3 * k), P_CREAM);
    } else if (i == 18) {
        c_rect(r.x + 5 * k, r.y + 5 * k, (int)(38 * k), (int)(38 * k), P_CREAM);
        for (int j = 0; j <= 3; j++) {
            c_rect(r.x + (5 + j * 12) * k, r.y + 5 * k, (j % 3 == 0 ? 2 : 1) * k, 38 * k, P_PLUM);
            c_rect(r.x + 5 * k, r.y + (5 + j * 12) * k, 38 * k, (j % 3 == 0 ? 2 : 1) * k, P_PLUM);
        }
        c_rect(r.x + 9 * k, r.y + 9 * k, (int)(7 * k), (int)(7 * k), P_PEACH);
        c_text_center_scale("5", r.x + 24 * k, r.y + 19 * k, 1, P_SKY);
        c_text_center_scale("9", r.x + 12 * k, r.y + 31 * k, 1, P_PLUM);
    } else if (i == 19) {
        c_rect(r.x + 4 * k, r.y + 4 * k, (int)(40 * k), (int)(40 * k), P_MINT);
        c_rect(r.x + 9 * k, r.y + 26 * k, (int)(30 * k), (int)(8 * k), P_CREAM2);
        c_rect(r.x + 14 * k, r.y + 18 * k, (int)(12 * k), (int)(18 * k), P_LAVENDER);
        c_rect(r.x + 14 * k, r.y + 18 * k, (int)(12 * k), (int)(3 * k), P_CREAM);
        c_circle(r.x + 20 * k, r.y + 15 * k, 5 * k, P_BUTTER);
        c_line(r.x + 20 * k, r.y + 15 * k, r.x + 28 * k, r.y + 10 * k, P_PLUM2);
        c_circle(r.x + 31 * k, r.y + 29 * k, 4 * k, P_ROSE);
        c_rect(r.x + 29 * k, r.y + 28 * k, 1 * k, 1 * k, P_PLUM);
        c_rect(r.x + 32 * k, r.y + 28 * k, 1 * k, 1 * k, P_PLUM);
    } else if (i == 20) {
        DrawRectangle((int)r.x, (int)r.y, (int)r.width, (int)(r.height * 0.55f), P_SKY);
        DrawCircleV((Vector2){ r.x + r.width * 0.72f, r.y + r.height * 0.24f }, 4.0f * k, P_BUTTER);
        float cx = r.x + r.width * 0.5f;
        for (int row = 0; row < 4; row++) {
            float w = (r.width * 0.18f) + row * r.width * 0.10f;
            float y = r.y + r.height * (0.40f + row * 0.11f);
            DrawRectangle((int)(cx - w * 0.5f), (int)y, (int)w, (int)(r.height * 0.07f),
                          row & 1 ? P_CREAM : P_MINT);
        }
        DrawCircleV((Vector2){ cx, r.y + r.height * 0.74f }, 4.2f * k, P_ROSE);
    } else if (i == 21) {
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++)
            c_rect(r.x + (5 + x * 9) * k, r.y + (5 + y * 9) * k, 9 * k, 9 * k,
                   (x + y) & 1 ? P_CREAM : P_PLUM2);
        c_circle(r.x + 14 * k, r.y + 14 * k, 4 * k, P_ROSE);
        c_circle(r.x + 32 * k, r.y + 32 * k, 4 * k, P_CREAM);
    } else if (i == 22) {
        c_rect(r.x + 5 * k, r.y + 5 * k, 38 * k, 38 * k, P_SAGE);
        for (int j = 1; j < 3; j++) {
            c_rect(r.x + (5 + j * 13) * k, r.y + 5 * k, 1 * k, 38 * k, P_CREAM);
            c_rect(r.x + 5 * k, r.y + (5 + j * 13) * k, 38 * k, 1 * k, P_CREAM);
        }
        c_circle(r.x + 16 * k, r.y + 16 * k, 5 * k, P_PLUM);
        c_circle(r.x + 29 * k, r.y + 29 * k, 5 * k, P_CREAM);
    } else if (i == 23) {
        c_rect(r.x + 5 * k, r.y + 5 * k, 38 * k, 38 * k, P_SKY);
        for (int j = 0; j < 4; j++) c_circle(r.x + (11 + j * 9) * k, r.y + 19 * k, 4 * k,
                                            j < 2 ? P_ROSE : P_CREAM);
        for (int j = 0; j < 4; j++) c_circle(r.x + (11 + j * 9) * k, r.y + 31 * k, 4 * k,
                                            j & 1 ? P_ROSE : P_CREAM);
    } else if (i == 24) {
        c_rect(r.x + 3 * k, r.y + 7 * k, 18 * k, 32 * k, P_SKY);
        c_rect(r.x + 27 * k, r.y + 7 * k, 18 * k, 32 * k, P_SKY);
        c_rect(r.x + 7 * k, r.y + 15 * k, 10 * k, 4 * k, P_CREAM);
        c_rect(r.x + 33 * k, r.y + 13 * k, 5 * k, 5 * k, P_ROSE);
        c_circle(r.x + 38 * k, r.y + 31 * k, 3 * k, P_CREAM);
    } else if (i == 25) {
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++)
            c_rect(r.x + (5 + x * 9) * k, r.y + (5 + y * 9) * k, 8 * k, 8 * k,
                   (x + y) & 1 ? P_MINT : P_SKY);
        c_circle(r.x + 23 * k, r.y + 23 * k, 4 * k, P_PLUM);
        c_rect(r.x + 9 * k, r.y + 9 * k, 2 * k, 6 * k, P_ROSE);
        c_rect(r.x + 7 * k, r.y + 11 * k, 6 * k, 2 * k, P_ROSE);
    } else if (i == 26) {
        c_rect(r.x + 8 * k, r.y + 8 * k, 32 * k, 32 * k, P_CREAM);
        c_rect_lines(r.x + 8 * k, r.y + 8 * k, 32 * k, 32 * k, 2 * k, P_PLUM);
        c_circle(r.x + 17 * k, r.y + 17 * k, 3 * k, P_PLUM);
        c_circle(r.x + 31 * k, r.y + 17 * k, 3 * k, P_PLUM);
        c_circle(r.x + 24 * k, r.y + 24 * k, 3 * k, P_PLUM);
        c_circle(r.x + 17 * k, r.y + 31 * k, 3 * k, P_PLUM);
        c_circle(r.x + 31 * k, r.y + 31 * k, 3 * k, P_PLUM);
    } else if (i == 27) {
        c_rect(r.x + 5 * k, r.y + 5 * k, 38 * k, 38 * k, P_CREAM);
        for (int y = 0; y < 3; y++) for (int x = 0; x < 3; x++)
            c_text_center_scale(TextFormat("%c", 'A' + (x + y * 3) % 9),
                r.x + (12 + x * 12) * k, r.y + (9 + y * 12) * k, 1, P_PLUM);
        c_rect_lines(r.x + 18 * k, r.y + 8 * k, 10 * k, 34 * k, 1 * k, P_ROSE);
    } else if (i == 28) {
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++)
            c_rect(r.x + (6 + x * 9) * k, r.y + (6 + y * 9) * k, 8 * k, 8 * k,
                   ((x * 3 + y * 5) % 7 < 3) ? P_PLUM : P_CREAM);
    } else if (i == 29) {
        c_rect(r.x + 9 * k, r.y + 6 * k, 28 * k, 36 * k, P_CREAM);
        c_rect_lines(r.x + 9 * k, r.y + 6 * k, 28 * k, 36 * k, 1 * k, P_PLUM2);
        c_circle(r.x + 19 * k, r.y + 21 * k, 4 * k, P_ROSE);
        c_circle(r.x + 27 * k, r.y + 21 * k, 4 * k, P_ROSE);
        DrawTriangle((Vector2){ r.x + 15 * k, r.y + 24 * k }, (Vector2){ r.x + 31 * k, r.y + 24 * k },
                     (Vector2){ r.x + 23 * k, r.y + 34 * k }, P_ROSE);
    } else if (i == 30) {
        for (int row = 0; row < 4; row++) for (int col = 0; col <= row; col++)
            c_rect(r.x + (13 - row * 3 + col * 7) * k, r.y + (6 + row * 8) * k, 6 * k, 8 * k,
                   (row + col) & 1 ? P_CREAM : P_PEACH);
    } else if (i == 31) {
        c_rect(r.x + 4 * k, r.y + 16 * k, 40 * k, 24 * k, P_SKY);
        c_circle(r.x + 18 * k, r.y + 28 * k, 7 * k, P_ROSE);
        DrawTriangle((Vector2){ r.x + 11 * k, r.y + 28 * k }, (Vector2){ r.x + 4 * k, r.y + 22 * k },
                     (Vector2){ r.x + 4 * k, r.y + 34 * k }, P_ROSE);
        c_rect(r.x + 20 * k, r.y + 8 * k, 18 * k, 6 * k, P_PEACH);
        c_line(r.x + 29 * k, r.y + 14 * k, r.x + 29 * k, r.y + 28 * k, P_CREAM);
    } else if (i == 32) {
        c_rect(r.x + 5 * k, r.y + 5 * k, 38 * k, 38 * k, P_LAVENDER);
        for (int j = 0; j < 5; j++)
            c_rect(r.x + (8 + j) * k, r.y + (34 - j * 6) * k, 24 * k, 6 * k,
                   j & 1 ? P_PEACH : P_BUTTER);
    } else if (i == 33) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_SKY);
        c_rect(r.x + 7 * k, r.y + 29 * k, 15 * k, 5 * k, P_MINT);
        c_rect(r.x + 27 * k, r.y + 19 * k, 15 * k, 5 * k, P_PEACH);
        c_rect(r.x + 20 * k, r.y + 20 * k, 8 * k, 10 * k, P_SAGE);
    } else if (i == 34) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_MINT);
        c_circle(r.x + 16 * k, r.y + 16 * k, 9 * k, P_SAGE);
        c_circle(r.x + 32 * k, r.y + 32 * k, 7 * k, P_PLUM);
        c_rect(r.x + 31 * k, r.y + 18 * k, 2 * k, 7 * k, P_BUTTER);
    } else if (i == 35) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_PLUM);
        for (int j = 0; j < 4; j++)
            c_rect(r.x + (7 + j * 10) * k, r.y + 8 * k, 7 * k, 32 * k,
                   j & 1 ? P_PEACH : P_MINT);
        c_rect(r.x + 9 * k, r.y + 26 * k, 5 * k, 4 * k, P_CREAM);
        c_rect(r.x + 29 * k, r.y + 16 * k, 5 * k, 4 * k, P_CREAM);
    } else if (i == 36) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_PLUM2);
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++)
            c_rect(r.x + (8 + x * 8) * k, r.y + (8 + y * 8) * k, 6 * k, 6 * k,
                   (x == 0 || y == 0) ? P_CREAM2 : P_LAVENDER);
        c_circle(r.x + 15 * k, r.y + 15 * k, 4 * k, P_SAGE);
        c_circle(r.x + 33 * k, r.y + 33 * k, 4 * k, P_ROSE);
    } else if (i == 37) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_CREAM2);
        c_rect(r.x + 9 * k, r.y + 13 * k, 14 * k, 16 * k, P_CREAM);
        c_rect(r.x + 10 * k, r.y + 14 * k, 12 * k, 6 * k, P_PLUM2);
        c_rect(r.x + 23 * k, r.y + 17 * k, 4 * k, 8 * k, P_CREAM);
        DrawTriangle((Vector2){ r.x + 30 * k, r.y + 29 * k }, (Vector2){ r.x + 38 * k, r.y + 29 * k },
                     (Vector2){ r.x + 34 * k, r.y + 19 * k }, P_PEACH);
    } else if (i == 38) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_MINT);
        for (int j = 0; j < 3; j++) {
            c_rect(r.x + (10 + j * 12) * k, r.y + 19 * k, 2 * k, 14 * k, P_SAGE);
            c_circle(r.x + (11 + j * 12) * k, r.y + 17 * k, 5 * k,
                     j == 0 ? P_ROSE : j == 1 ? P_BUTTER : P_PEACH);
            c_circle(r.x + (11 + j * 12) * k, r.y + 17 * k, 2 * k, P_CREAM);
        }
    } else if (i == 39) {
        c_rect(r.x + 4 * k, r.y + 30 * k, 40 * k, 14 * k, P_LAVENDER);
        c_rect(r.x + 14 * k, r.y + 17 * k, 8 * k, 13 * k, P_SAGE);
        c_rect(r.x + 17 * k, r.y + 14 * k, 2 * k, 3 * k, P_CREAM);
        c_line(r.x + 23 * k, r.y + 20 * k, r.x + 34 * k, r.y + 9 * k, P_BUTTER);
        c_circle(r.x + 33 * k, r.y + 10 * k, 4 * k, P_ROSE);
    } else if (i == 40) {
        c_rect(r.x + 6 * k, r.y + 4 * k, 36 * k, 40 * k, P_CREAM);
        for (int j = 0; j < 5; j++) c_rect(r.x + 9 * k, r.y + (8 + j * 7) * k, 30 * k, 1 * k, P_LAVENDER);
        c_rect(r.x + 18 * k, r.y + 12 * k, 12 * k, 22 * k, P_BUTTER);
        c_rect_lines(r.x + 18 * k, r.y + 12 * k, 12 * k, 22 * k, 1 * k, P_PLUM);
    } else if (i == 41) {
        c_rect(r.x + 5 * k, r.y + 5 * k, 38 * k, 38 * k, P_CREAM);
        for (int j = 0; j <= 3; j++) {
            c_rect(r.x + (5 + j * 12) * k, r.y + 5 * k, 1 * k, 38 * k, P_PLUM2);
            c_rect(r.x + 5 * k, r.y + (5 + j * 12) * k, 38 * k, 1 * k, P_PLUM2);
        }
        c_line(r.x + 10 * k, r.y + 10 * k, r.x + 18 * k, r.y + 18 * k, P_ROSE);
        c_line(r.x + 18 * k, r.y + 10 * k, r.x + 10 * k, r.y + 18 * k, P_ROSE);
        c_circle(r.x + 29 * k, r.y + 29 * k, 5 * k, P_SKY);
    } else if (i == 42) {
        c_rect(r.x + 7 * k, r.y + 12 * k, 22 * k, 30 * k, P_CREAM);
        c_rect_lines(r.x + 7 * k, r.y + 12 * k, 22 * k, 30 * k, 1 * k, P_PLUM);
        c_rect(r.x + 20 * k, r.y + 7 * k, 22 * k, 30 * k, P_PLUM);
        c_rect_lines(r.x + 22 * k, r.y + 9 * k, 18 * k, 26 * k, 1 * k, P_LAVENDER);
    } else if (i == 43) {
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++)
            c_circle(r.x + (8 + x * 11) * k, r.y + (8 + y * 11) * k, 2 * k, P_PLUM);
        c_line(r.x + 8 * k, r.y + 8 * k, r.x + 19 * k, r.y + 8 * k, P_ROSE);
        c_line(r.x + 19 * k, r.y + 8 * k, r.x + 19 * k, r.y + 19 * k, P_SKY);
    } else if (i == 44) {
        c_line(r.x + 9 * k, r.y + 37 * k, r.x + 25 * k, r.y + 9 * k, P_PEACH);
        c_line(r.x + 15 * k, r.y + 37 * k, r.x + 31 * k, r.y + 9 * k, P_PEACH);
        for (int j = 0; j < 4; j++) c_line(r.x + (9 + j * 4) * k, r.y + (34 - j * 8) * k,
                                           r.x + (15 + j * 4) * k, r.y + (34 - j * 8) * k, P_CREAM);
        c_line(r.x + 30 * k, r.y + 30 * k, r.x + 18 * k, r.y + 16 * k, P_ROSE);
        c_circle(r.x + 18 * k, r.y + 16 * k, 3 * k, P_ROSE);
    } else if (i == 45) {
        c_rect(r.x + 5 * k, r.y + 9 * k, 38 * k, 30 * k, P_PEACH);
        for (int j = 0; j < 3; j++) c_circle(r.x + (11 + j * 12) * k, r.y + 18 * k, 5 * k, P_SAGE);
        for (int j = 0; j < 3; j++) c_circle(r.x + (11 + j * 12) * k, r.y + 30 * k, 5 * k, P_SAGE);
        c_circle(r.x + 9 * k, r.y + 24 * k, 2 * k, P_SKY);
        c_circle(r.x + 32 * k, r.y + 24 * k, 2 * k, P_SKY);
    } else if (i == 46) {
        c_rect(r.x + 7 * k, r.y + 7 * k, 24 * k, 32 * k, P_CREAM);
        c_rect_lines(r.x + 7 * k, r.y + 7 * k, 24 * k, 32 * k, 1 * k, P_PLUM);
        c_circle(r.x + 30 * k, r.y + 27 * k, 7 * k, P_ROSE);
        DrawTriangle((Vector2){ r.x + 23 * k, r.y + 27 * k }, (Vector2){ r.x + 16 * k, r.y + 22 * k },
                     (Vector2){ r.x + 16 * k, r.y + 32 * k }, P_ROSE);
    } else if (i == 47) {
        c_rect(r.x + 9 * k, r.y + 6 * k, 28 * k, 38 * k, P_CREAM);
        c_rect_lines(r.x + 9 * k, r.y + 6 * k, 28 * k, 38 * k, 1 * k, P_PLUM);
        c_text_center_scale("Q", r.x + 23 * k, r.y + 12 * k, 2, P_ROSE);
        c_circle(r.x + 23 * k, r.y + 30 * k, 5 * k, P_ROSE);
    } else if (i == 48) {
        c_rect(r.x + 6 * k, r.y + 13 * k, 38 * k, 22 * k, P_CREAM);
        c_rect_lines(r.x + 6 * k, r.y + 13 * k, 38 * k, 22 * k, 2 * k, P_PLUM);
        c_rect(r.x + 24 * k, r.y + 15 * k, 1 * k, 18 * k, P_PLUM2);
        c_circle(r.x + 15 * k, r.y + 24 * k, 2 * k, P_PLUM);
        c_circle(r.x + 31 * k, r.y + 20 * k, 2 * k, P_PLUM);
        c_circle(r.x + 35 * k, r.y + 28 * k, 2 * k, P_PLUM);
    } else if (i == 49) {
        for (int j = 0; j < 3; j++) {
            float o = j * 6 * k, sz = (38 - j * 12) * k;
            c_rect_lines(r.x + 5 * k + o, r.y + 6 * k + o, sz, sz, 2 * k, P_PLUM);
        }
        c_circle(r.x + 11 * k, r.y + 12 * k, 3 * k, P_ROSE);
        c_circle(r.x + 32 * k, r.y + 33 * k, 3 * k, P_SKY);
    } else if (i == 50) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 28, 22, 30, 255 });
        c_rect(r.x + 8 * k, r.y + 8 * k, 12 * k, 30 * k, (Color){ 74, 46, 44, 255 });
        c_rect(r.x + 28 * k, r.y + 8 * k, 12 * k, 30 * k, (Color){ 60, 44, 58, 255 });
        c_rect(r.x + 20 * k, r.y + 8 * k, 8 * k, 30 * k, (Color){ 16, 12, 18, 255 });
        c_line(r.x + 8 * k, r.y + 8 * k, r.x + 20 * k, r.y + 20 * k, P_BUTTER);
        c_line(r.x + 40 * k, r.y + 8 * k, r.x + 28 * k, r.y + 20 * k, P_BUTTER);
        c_rect(r.x + 22 * k, r.y + 30 * k, 4 * k, 6 * k, P_ROSE);
    } else if (i == 51) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 48, 44, 50, 255 });
        c_rect(r.x + 4 * k, r.y + 18 * k, 40 * k, 10 * k, (Color){ 28, 26, 32, 255 });
        c_rect(r.x + 8 * k, r.y + 8 * k, 12 * k, 8 * k, P_PEACH);
        c_rect(r.x + 24 * k, r.y + 6 * k, 14 * k, 10 * k, P_LAVENDER);
        c_rect(r.x + 6 * k, r.y + 21 * k, 3 * k, 4 * k, P_BUTTER);
        c_rect(r.x + 34 * k, r.y + 21 * k, 3 * k, 4 * k, P_BUTTER);
        c_rect(r.x + 18 * k, r.y + 22 * k, 12 * k, 7 * k, P_ROSE);
        c_circle(r.x + 21 * k, r.y + 31 * k, 2 * k, P_PLUM);
        c_circle(r.x + 27 * k, r.y + 31 * k, 2 * k, P_PLUM);
        c_rect(r.x + 24 * k, r.y + 35 * k, 2 * k, 2 * k, P_SKY);
    } else if (i == 52) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 28, 22, 30, 255 });
        c_rect(r.x + 16 * k, r.y + 18 * k, 16 * k, 24 * k, P_CREAM);
        c_rect(r.x + 16 * k, r.y + 36 * k, 16 * k, 6 * k, P_PEACH);
        c_circle(r.x + 24 * k, r.y + 12 * k, 7 * k, P_BUTTER);
        c_circle(r.x + 24 * k, r.y + 15 * k, 3 * k, P_CREAM);
        c_rect(r.x + 20 * k, r.y + 24 * k, 2 * k, 2 * k, P_PLUM);
        c_rect(r.x + 27 * k, r.y + 24 * k, 2 * k, 2 * k, P_PLUM);
    } else if (i == 53) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_LAVENDER);
        c_circle(r.x + 16 * k, r.y + 22 * k, 13 * k, (Color){ 226, 222, 240, 210 });
        c_circle(r.x + 12 * k, r.y + 20 * k, 2 * k, P_PLUM);
        c_circle(r.x + 19 * k, r.y + 20 * k, 2 * k, P_PLUM);
        c_rect(r.x + 20 * k, r.y + 30 * k, 20 * k, 9 * k, P_SAGE);
        c_rect(r.x + 24 * k, r.y + 26 * k, 4 * k, 9 * k, P_SAGE);
        c_rect(r.x + 31 * k, r.y + 26 * k, 4 * k, 9 * k, P_SAGE);
    } else if (i == 54) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_PEACH);
        c_circle(r.x + 24 * k, r.y + 22 * k, 15 * k, P_CREAM);
        c_rect(r.x + 12 * k, r.y + 10 * k, 24 * k, 7 * k, P_PLUM2);
        c_rect(r.x + 16 * k, r.y + 21 * k, 4 * k, 4 * k, P_PLUM);
        c_rect(r.x + 28 * k, r.y + 21 * k, 4 * k, 4 * k, P_PLUM);
        c_rect(r.x + 20 * k, r.y + 30 * k, 10 * k, 3 * k, P_ROSE);
        c_rect(r.x + 34 * k, r.y + 30 * k, 8 * k, 8 * k, P_BUTTER);
    } else if (i == 55) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 24, 20, 30, 255 });
        c_circle(r.x + 24 * k, r.y + 24 * k, 13 * k, (Color){ 255, 255, 255, 0 });
        c_circle(r.x + 24 * k, r.y + 24 * k, 11 * k, P_ROSE);
        c_circle(r.x + 24 * k, r.y + 24 * k, 7 * k, (Color){ 24, 20, 30, 255 });
        c_circle(r.x + 24 * k, r.y + 24 * k, 3 * k, P_BUTTER);
        c_rect(r.x + 22 * k, r.y + 4 * k, 4 * k, 10 * k, P_CREAM);
        c_rect(r.x + 22 * k, r.y + 34 * k, 4 * k, 10 * k, P_CREAM);
    } else if (i == 56) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 18, 14, 34, 255 });
        for (int j = 0; j < 3; j++) {
            float s2 = (10 + j * 7) * k;
            c_rect_lines(r.x + 24 * k - s2, r.y + 24 * k - s2, s2 * 2, s2 * 2, 2 * k,
                         j == 0 ? P_ROSE : j == 1 ? P_SKY : P_BUTTER);
        }
        c_circle(r.x + 24 * k, r.y + 24 * k, 3 * k, P_CREAM);
    } else if (i == 57) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 42, 54, 44, 255 });
        c_rect(r.x + 22 * k, r.y + 22 * k, 4 * k, 20 * k, P_SAGE);
        for (int j = 0; j < 5; j++) {
            float a = j * 1.256f;
            c_circle(r.x + 24 * k + cosf(a) * 10 * k, r.y + 18 * k + sinf(a) * 10 * k,
                     6 * k, j & 1 ? P_ROSE : P_BUTTER);
        }
        c_circle(r.x + 24 * k, r.y + 18 * k, 6 * k, P_CREAM);
    } else if (i == 58) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 10, 30, 36, 255 });
        c_circle(r.x + 24 * k, r.y + 22 * k, 14 * k, P_SKY);
        c_circle(r.x + 24 * k, r.y + 22 * k, 10 * k, (Color){ 10, 30, 36, 255 });
        c_circle(r.x + 18 * k, r.y + 18 * k, 3 * k, P_CREAM);
        c_circle(r.x + 30 * k, r.y + 18 * k, 3 * k, P_CREAM);
        c_rect(r.x + 14 * k, r.y + 34 * k, 20 * k, 3 * k, P_MINT);
    } else if (i == 59) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 34, 30, 52, 255 });
        for (int j = 0; j < 4; j++) {
            float x = r.x + (7 + j * 10) * k;
            float h = (12 + (j % 3) * 7) * k;
            c_rect(x, r.y + 40 * k - h, 8 * k, h, j & 1 ? P_PLUM2 : P_SKY);
            for (int w = 0; w < 2; w++) c_rect(x + 2 * k, r.y + 40 * k - h + 4 * k + w * 6 * k,
                                              2 * k, 2 * k, P_BUTTER);
        }
        c_rect(r.x + 22 * k, r.y + 34 * k, 4 * k, 6 * k, P_ROSE);
    } else if (i < 65) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 28, 20, 28, 255 });
        c_circle(r.x + 24 * k, r.y + 24 * k, 12 * k, P_ROSE);
        c_circle(r.x + 24 * k, r.y + 24 * k, 7 * k, (Color){ 28, 20, 28, 255 });
        c_circle(r.x + 24 * k, r.y + 24 * k, 3 * k, P_BUTTER);
        c_rect(r.x + 22 * k, r.y + 4 * k, 4 * k, 9 * k, P_CREAM);
        c_rect(r.x + 22 * k, r.y + 35 * k, 4 * k, 9 * k, P_CREAM);
    } else if (i < 70) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_PEACH);
        c_circle(r.x + 24 * k, r.y + 14 * k, 9 * k, P_CREAM);
        c_rect(r.x + 17 * k, r.y + 23 * k, 14 * k, 15 * k, P_MINT);
        c_rect(r.x + 31 * k, r.y + 18 * k, 3 * k, 20 * k, P_BUTTER);
        c_rect(r.x + 29 * k, r.y + 35 * k, 7 * k, 3 * k, P_PLUM);
    } else if (i < 75) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_CREAM2);
        c_rect_lines(r.x + 9 * k, r.y + 9 * k, 30 * k, 30 * k, 2 * k, P_PLUM);
        c_rect(r.x + 14 * k, r.y + 14 * k, 8 * k, 8 * k, P_MINT);
        c_rect(r.x + 26 * k, r.y + 26 * k, 8 * k, 8 * k, P_ROSE);
        c_line(r.x + 22 * k, r.y + 22 * k, r.x + 30 * k, r.y + 30 * k, P_BUTTER);
    } else if (i < 80) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 18, 14, 34, 255 });
        DrawTriangle((Vector2){ r.x + 10 * k, r.y + 26 * k }, (Vector2){ r.x + 38 * k, r.y + 26 * k },
                     (Vector2){ r.x + 24 * k, r.y + 10 * k }, P_SKY);
        c_rect(r.x + 18 * k, r.y + 26 * k, 12 * k, 5 * k, P_ROSE);
        c_rect(r.x + 6 * k, r.y + 34 * k, 30 * k, 2 * k, P_BUTTER);
    } else if (i < 85) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, (Color){ 28, 24, 36, 255 });
        DrawTriangle((Vector2){ r.x + 6 * k, r.y + 24 * k }, (Vector2){ r.x + 42 * k, r.y + 24 * k },
                     (Vector2){ r.x + 24 * k, r.y + 9 * k }, P_LAVENDER);
        DrawTriangle((Vector2){ r.x + 6 * k, r.y + 24 * k }, (Vector2){ r.x + 42 * k, r.y + 24 * k },
                     (Vector2){ r.x + 24 * k, r.y + 39 * k }, P_LAVENDER);
        c_circle(r.x + 24 * k, r.y + 24 * k, 6 * k, P_SKY);
        c_circle(r.x + 24 * k, r.y + 24 * k, 3 * k, P_PLUM);
    } else if (i < 90) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_MINT);
        c_circle(r.x + 24 * k, r.y + 24 * k, 12 * k, P_CREAM);
        c_circle(r.x + 24 * k, r.y + 24 * k, 5 * k, P_ROSE);
        c_line(r.x + 13 * k, r.y + 13 * k, r.x + 35 * k, r.y + 35 * k, P_PLUM2);
        c_line(r.x + 35 * k, r.y + 13 * k, r.x + 13 * k, r.y + 35 * k, P_PLUM2);
    } else if (i < 95) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_LAVENDER);
        c_rect(r.x + 18 * k, r.y + 14 * k, 12 * k, 26 * k, P_PLUM2);
        c_rect(r.x + 14 * k, r.y + 9 * k, 20 * k, 7 * k, P_CREAM);
        c_rect(r.x + 12 * k, r.y + 30 * k, 24 * k, 8 * k, P_SAGE);
        c_circle(r.x + 24 * k, r.y + 18 * k, 2 * k, P_BUTTER);
    } else if (i < 100) {
        c_rect(r.x + 4 * k, r.y + 4 * k, 40 * k, 40 * k, P_PLUM);
        c_circle(r.x + 30 * k, r.y + 16 * k, 9 * k, P_BUTTER);
        c_circle(r.x + 34 * k, r.y + 13 * k, 7 * k, P_PLUM);
        c_circle(r.x + 14 * k, r.y + 30 * k, 2 * k, P_CREAM);
        c_circle(r.x + 22 * k, r.y + 24 * k, 2 * k, P_CREAM);
        c_circle(r.x + 10 * k, r.y + 18 * k, 1 * k, P_CREAM);
    } else {
        c_rect(r.x + 6 * k, r.y + 6 * k, 36 * k, 36 * k, P_LAVENDER);
    }
}

static void draw_menu_board(const MenuLayout *l, float t) {
    float s = l->s;
    int u = l->u;
    Rectangle b = l->board;
    pixel_panel(b, P_CREAM, P_PLUM, 3.0f * s);

    DrawRectangle((int)(b.x + 3 * s), (int)(b.y + 3 * s), (int)(b.width - 6 * s),
                  (int)(10 * s), P_PEACH);
    text_px("SELECT A GAME", b.x + 20.0f * s, b.y + 24.0f * s, u, P_PLUM);
    int sub = u - 2;
    if (sub < 2) sub = 2;
    text_px("ARROWS / MOUSE", b.x + 20.0f * s, b.y + 30.0f * s + 8.0f * (u - 1),
            sub, P_PLUM2);

    int row_scale = (int)(2.2f * s + 0.5f);
    if (row_scale < 2) row_scale = 2;

    int page = selected / 7;
    char pagebuf[12];
    int pages = (game_count + 6) / 7;
    snprintf(pagebuf, sizeof pagebuf, "%d/%d", page + 1, pages);
    int psc = (int)(1.5f * s);
    if (psc < 1) psc = 1;
    text_px_right(pagebuf, b.x + b.width - 14.0f * s, b.y + 6.0f * s, psc, P_PLUM2);

    for (int vi = 0; vi < 7; vi++) {
        int i = page * 7 + vi;
        if (i >= game_count) break;
        Rectangle r = l->rows[vi];
        bool on = i == selected;
        if (on) {
            DrawRectangle((int)(r.x + 4 * s), (int)(r.y + 4 * s), (int)r.width, (int)r.height,
                          (Color){ 61, 47, 66, 46 });
            DrawRectangle((int)r.x, (int)r.y, (int)r.width, (int)r.height, P_PEACH);
            DrawRectangleLinesEx(r, 2.0f * s, P_PLUM);
        } else {
            DrawRectangle((int)r.x, (int)r.y, (int)r.width, (int)r.height, P_CREAM2);
            DrawRectangleLinesEx(r, 1.0f * s, P_PLUM2);
        }

        Rectangle icon = { r.x + 12.0f * s, r.y + 12.0f * s,
                           r.height - 24.0f * s, r.height - 24.0f * s };
        draw_icon(i, icon, u);

        static const char *row_titles[100] = {
            "PADDLE DUEL", "NIBBLE", "BRICK BUSTER", "BLOCK DROP", "ROCK STORM", "SPACE RAIDERS",
            "NUMBER MERGE", "MINEFIELD", "BLACKJACK", "ROAD HOPPER", "GEM SWAP", "LIGHTS OUT",
            "SIMON SAYS", "BOX PUSH", "JUMP KID", "STAR SWARM", "GARDEN DIG", "TURBO LANE",
            "NUMBER GRID", "TINY TOWERS", "SKY DRIFT", "CROWN CHASE", "FLIP FIELD", "FOUR DROP",
            "SEA SEARCH", "DEEP FIELD", "POKER DICE", "WORD HUNT", "PIXEL NONOGRAM", "HEART TRICK",
            "PAIR PYRAMID", "TINY CATCH", "TOWER STACK", "BOUNCE UP", "BOOM GARDEN", "RHYTHM TAP",
            "DUNGEON BYTE", "CLOUD CAFE", "PIXEL GARDEN", "ONE BUTTON DUNGEON", "ENDLESS LIFT", "TIC TAC TOE",
            "MEMORY MATCH", "DOTS & BOXES", "SNAKES & LADDERS", "MANCALA", "GO FISH", "OLD MAID",
            "DOMINOES", "NINE MEN'S MORRIS", "HELL BYTE", "BYTE CITY 3D", "LUM", "MX. BORROW",
            "MUGSHOT", "NULL SECTOR", "GRAVITY RUN", "IRON BLOOM", "DEEP SIX", "SKYLINE HEIST",
            "ASHFALL", "TIDE BREAK", "STATIC SAINT", "GLASS WARDEN", "LAST LAMP", "MOSS KNIGHT",
            "TIN COURIER", "DUNE TOW", "CROWN OF RUST", "ORCHARD 9", "ROOM 404", "SALT MACHINE",
            "LIGHTWELL", "DEEP ARCHIVE", "TINY GIANT", "DUST RUN", "HULL DIVER", "MAG LEV",
            "ORBIT SCOOP", "TOWER LIFT", "NIGHT SHIFT 3D", "HOLLOW FLOOR", "SIGNAL LOST", "THE TENANT",
            "COLD ROOM", "ZERO-G FOOTBALL", "DRONE DERBY", "SPLASH COURT", "RING TOSS", "BOWLING 3D",
            "ANTENNA", "SWARM GARDEN", "BRIDGE BUILDER", "SIGNAL TOWER", "FOUNDRY", "MOTH MUSEUM",
            "PAPER MOON", "TAPE LOOP", "SMALL GOD", "THE LAST WINDOW"
        };
        static const char *row_rules[100] = {
            "PONG RULES", "SNAKE RULES", "BREAKOUT RULES", "GUIDELINE CORE", "ASTEROIDS RULES", "INVADERS RULES",
            "2048 RULES", "MINESWEEPER", "CASINO RULES", "FROGGER RULES", "MATCH-3", "FLIP PUZZLE",
            "MEMORY PADS", "SOKOBAN", "PLATFORMER", "BULLET HELL", "DIG & COLLECT", "TOP-DOWN RACER",
            "SUDOKU", "TOWER DEFENSE", "BONUS / SKY ROAD", "CHECKERS", "REVERSI", "CONNECT FOUR",
            "BATTLESHIP", "MINESWEEPER XL", "POKER DICE", "WORD SEARCH", "NONOGRAM", "HEARTS",
            "PYRAMID", "FISHING", "STACKER", "BOUNCER", "BOMB MAZE", "RHYTHM",
            "ROGUELIKE", "ORDER PUZZLE", "COZY GROW", "ONE BUTTON", "ELEVATOR", "3 IN A ROW",
            "MEMORY", "DOTS", "RACE", "SOW", "CARD ASK", "CARD DRAW",
            "TILE MATCH", "MORRIS", "RAYCAST FPS", "3D CITY", "THE LAST CANDLE", "HALF A GHOST",
            "FACE MATCH", "FPS ARENA", "TUNNEL RUNNER", "3D BOSS", "3D DIVE", "3D ROOFTOPS",
            "DEFEND THE BRAZIER", "VALVE HUNT", "ESCORT", "CRYSTAL DEFENSE", "DARK MAZE", "BOSS FIGHT",
            "ROOFTOP DELIVERY", "ESCORT", "MECH DUEL", "REPAIR", "SHIFTING ROOM", "VALVE PUZZLE",
            "MIRROR BEAM", "MEMORY SCAN", "SCALE PUZZLE", "CANYON RACE", "SUB TUNNEL", "TRACK RACE",
            "ORBITAL SALVAGE", "CARGO LIFT", "STEALTH", "STALKER", "ANTENNA", "APARTMENT",
            "FREEZER", "SPORTS", "RACE", "VOLLEYBALL", "TOSS", "BOWLING",
            "TOWER DEFENSE", "TURRETS", "BUILD", "BEAM ROUTE", "SORTING", "LIGHT EXHIBITS",
            "FOLD", "REWIND", "TERRAFORM", "MEMORIES"
        };

        float tx = icon.x + icon.width + 12.0f * s;
        text_px(row_titles[i], tx, r.y + 14.0f * s, row_scale, P_PLUM);
        text_px(row_rules[i], tx, r.y + 20.0f * s + 8.0f * row_scale,
                row_scale - 1 > 0 ? row_scale - 1 : 1, P_PLUM2);

        if (game_p2_support(i)) {
            float bw = 20.0f * s, bh = 11.0f * s;
            float bx = r.x + r.width - bw - 24.0f * s;
            float by = r.y + r.height - bh - 6.0f * s;
            c_rect(bx, by, bw, bh, core_two_player() ? P_BUTTER : P_MINT);
            c_rect_lines(bx, by, bw, bh, 1.0f * s, P_PLUM2);
            c_text_center_scale("2P", bx + bw * 0.5f, by + 2.0f * s,
                                s >= 1.4f ? 1 : 1, P_PLUM);
        }

        if (on) {
            float blink = 0.55f + 0.45f * sinf(t * 4.0f);
            unsigned char a = (unsigned char)(120 + 135 * blink);
            text_px_right(">", r.x + r.width - 10.0f * s,
                          r.y + r.height * 0.5f - 4.0f * row_scale,
                          row_scale, (Color){ 61, 47, 66, a });
        }
    }

    int filled = game_count - page * 7;
    if (filled < 7 && filled >= 0) {
        float yy = l->rows[filled].y + (l->rows[6].y - l->rows[filled].y) * 0.40f;
        float mx = b.x + b.width * 0.5f;
        c_text_center_scale("100 GAMES", mx, yy, 2, P_PLUM2);
        c_text_center_scale("COLLECTION COMPLETE", mx, yy + 22.0f * s, 1, P_PLUM2);
        c_text_center_scale("40 NEW TEXTURED 3D GAMES", mx, yy + 36.0f * s, 1, P_PLUM2);
        for (int d = 0; d < 5; d++)
            c_circle(mx - 32.0f * s + d * 16.0f * s, yy + 54.0f * s, 3.0f * s,
                     d == 2 ? P_BUTTER : P_MINT);
    }

    // Roadmap marker at the bottom of the board.
    float py = b.y + b.height - 42.0f * s;
    int small = u - 1 > 0 ? u - 1 : 1;
    text_px("100 GAMES BUILT", b.x + 20.0f * s, py, small, P_PLUM2);
    float dot_step = (b.width - 40.0f * s) / 10.0f;
    if (dot_step > 14.0f * s) dot_step = 14.0f * s;
    float bx = b.x + 20.0f * s;
    float dy = py + 8.0f * small + 5.0f * s;
    for (int i = 0; i < 10; i++) {
        Rectangle dot = { bx + i * dot_step, dy, 5.0f * s, 5.0f * s };
        DrawRectangleRec(dot, i < 4 ? P_PEACH : P_MINT);
        DrawRectangleLinesEx(dot, 1.0f * s, P_PLUM2);
    }
}

// ---------------------------------------------------------------------------
// Preview screen: tiny procedural pastel scenes, not screenshots.
// ---------------------------------------------------------------------------

static void preview_paddle(Rectangle r, float t, float s) {
    int ps = (int)(2.0f * s + 0.5f);
    if (ps < 2) ps = 2;
    DrawRectangleRec(r, P_PLUM);

    // Scoreboard strip.
    Rectangle scorebar = { r.x, r.y, r.width, 64.0f * s };
    DrawRectangleRec(scorebar, P_LAVENDER);
    DrawRectangle((int)r.x, (int)(scorebar.y + scorebar.height), (int)r.width,
                  (int)(3 * s), P_PLUM);
    text_px("7", r.x + 42 * s, r.y + 12 * s, ps + 2, P_PLUM);
    text_px_right("5", r.x + r.width - 42 * s, r.y + 12 * s, ps + 2, P_PLUM);
    text_px("FIRST TO 15", r.x + r.width * 0.5f - c_text_width("FIRST TO 15", ps) * 0.5f,
            r.y + 28 * s, ps, P_PLUM2);

    // Crowd silhouettes.
    for (int i = 0; i < 26; i++) {
        float cx = r.x + 24 * s + i * 24 * s;
        float cy = r.y + 74 * s + (i % 2) * 6 * s;
        DrawRectangle((int)cx, (int)cy, (int)(8 * s), (int)(8 * s),
                      (i % 3 == 0) ? P_PEACH : (i % 3 == 1) ? P_MINT : P_BUTTER);
        DrawRectangle((int)(cx + 2 * s), (int)(cy - 4 * s), (int)(4 * s), (int)(4 * s), P_CREAM);
    }

    // Court.
    Rectangle court = { r.x + 34 * s, r.y + 92 * s, r.width - 68 * s, r.height - 118 * s };
    DrawRectangleRec(court, P_MINT);
    DrawRectangle((int)court.x, (int)(court.y + court.height * 0.5f),
                  (int)court.width, (int)(court.height * 0.5f), P_SAGE);
    DrawRectangleLinesEx(court, 3.0f * s, P_CREAM);

    for (float y = court.y + 6 * s; y < court.y + court.height - 6 * s; y += 14 * s)
        DrawRectangle((int)(court.x + court.width * 0.5f - 1 * s), (int)y, (int)(2 * s),
                      (int)(7 * s), P_CREAM);
    DrawCircleLines((int)(court.x + court.width * 0.5f),
                    (int)(court.y + court.height * 0.5f), 32.0f * s, P_CREAM);
    DrawCircleLines((int)(court.x + court.width * 0.5f),
                    (int)(court.y + court.height * 0.5f), 33.0f * s,
                    (Color){ 250, 240, 226, 100 });

    float cy = court.y + court.height * 0.5f;
    DrawRectangle((int)(court.x + 14 * s), (int)(cy - 36 * s), (int)(6 * s), (int)(72 * s), P_BUTTER);
    DrawRectangle((int)(court.x + court.width - 20 * s), (int)(cy - 28 * s),
                  (int)(6 * s), (int)(56 * s), P_ROSE);

    float bx = court.x + court.width * (0.5f + 0.30f * sinf(t * 1.9f));
    float by = court.y + court.height * (0.5f + 0.22f * sinf(t * 2.6f + 0.8f));
    for (int i = 4; i >= 1; i--)
        DrawCircleV((Vector2){ bx - i * 10 * s, by + i * 2 * s }, (4.0f + i) * s,
                    (Color){ 250, 240, 226, (unsigned char)(18 + i * 16) });
    DrawCircleV((Vector2){ bx, by }, 7.0f * s, P_CREAM);

    // Tiny spotlights.
    DrawTriangle((Vector2){ r.x + 40 * s, r.y + 60 * s },
                 (Vector2){ court.x + 80 * s, court.y + court.height },
                 (Vector2){ court.x + 180 * s, court.y + court.height },
                 (Color){ 255, 248, 238, 26 });
    DrawTriangle((Vector2){ r.x + r.width - 40 * s, r.y + 60 * s },
                 (Vector2){ court.x + court.width - 80 * s, court.y + court.height },
                 (Vector2){ court.x + court.width - 180 * s, court.y + court.height },
                 (Color){ 255, 248, 238, 26 });
}

static void preview_snake(Rectangle r, float t, float s) {
    int ps = (int)(2.0f * s + 0.5f);
    if (ps < 2) ps = 2;
    DrawRectangleRec(r, P_MINT);
    Rectangle board = { r.x + 16 * s, r.y + 34 * s, r.width - 32 * s, r.height - 48 * s };
    DrawRectangleRec(board, (Color){ 128, 168, 146, 120 });
    DrawRectangleLinesEx(board, 2.5f * s, P_PLUM);

    float cell = fminf(board.width / 18.0f, board.height / 10.0f);
    float gx0 = board.x + (board.width - cell * 18.0f) * 0.5f;
    float gy0 = board.y + (board.height - cell * 10.0f) * 0.5f;

    for (int y = 0; y <= 10; y++)
        DrawRectangle((int)board.x, (int)(gy0 + y * cell), (int)board.width, 1,
                      (Color){ 61, 47, 66, 35 });
    for (int x = 0; x <= 18; x++)
        DrawRectangle((int)(gx0 + x * cell), (int)board.y, 1, (int)board.height,
                      (Color){ 61, 47, 66, 35 });

    static const int sx[12] = { 2, 3, 4, 5, 6, 6, 6, 7, 8, 9, 9, 9 };
    static const int sy[12] = { 7, 7, 7, 7, 7, 6, 5, 5, 5, 5, 4, 3 };
    for (int i = 0; i < 12; i++) {
        Rectangle seg = { gx0 + sx[i] * cell + 2 * s, gy0 + sy[i] * cell + 2 * s,
                          cell - 4 * s, cell - 4 * s };
        Color c = i == 11 ? P_BUTTER : (i < 3 ? (Color){ 108, 148, 126, 255 } : P_SAGE);
        DrawRectangleRec(seg, c);
        DrawRectangleLinesEx(seg, 1.0f, (Color){ 61, 47, 66, 120 });
        DrawRectangle((int)seg.x + 2, (int)seg.y + 2, (int)seg.width - 4, 2,
                      (Color){ 255, 248, 238, 80 });
    }

    // Head eyes.
    float hx = gx0 + sx[11] * cell, hy = gy0 + sy[11] * cell;
    DrawRectangle((int)(hx + cell * 0.18f), (int)(hy + cell * 0.30f),
                  (int)(cell * 0.16f), (int)(cell * 0.16f), P_PLUM);
    DrawRectangle((int)(hx + cell * 0.66f), (int)(hy + cell * 0.30f),
                  (int)(cell * 0.16f), (int)(cell * 0.16f), P_PLUM);

    // Food with a soft glow.
    float fx = gx0 + 13 * cell + cell * 0.5f;
    float fy = gy0 + 6 * cell + cell * 0.5f + sinf(t * 4.0f) * 2.0f * s;
    DrawCircleV((Vector2){ fx, fy }, cell * 0.55f, (Color){ 226, 142, 150, 55 });
    DrawRectangle((int)(fx - cell * 0.34f), (int)(fy - cell * 0.34f),
                  (int)(cell * 0.68f), (int)(cell * 0.68f), P_ROSE);
    DrawRectangle((int)(fx - cell * 0.22f), (int)(fy - cell * 0.24f),
                  (int)(cell * 0.18f), (int)(cell * 0.18f), P_CREAM);

    // Leaves in the corners.
    DrawRectangle((int)(gx0 + 15 * cell), (int)(gy0 + 1 * cell), (int)(cell * 0.5f),
                  (int)(cell * 0.8f), P_SAGE);
    DrawRectangle((int)(gx0 + 15.4f * cell), (int)(gy0 + 0.7f * cell), (int)(cell * 0.7f),
                  (int)(cell * 0.4f), P_MINT);
    DrawRectangle((int)(gx0 + 2 * cell), (int)(gy0 + 1.2f * cell), (int)(cell * 0.5f),
                  (int)(cell * 0.8f), P_SAGE);

    text_px("SCORE 12", board.x + 8 * s, board.y - (8 * ps + 4) * s, ps, P_PLUM);
    text_px("LV 3", board.x + board.width - c_text_width("LV 3", ps) - 8 * s,
            board.y - (8 * ps + 4) * s, ps, P_PLUM2);
}

static void preview_block(Rectangle r, float t, float s) {
    int ps = (int)(2.0f * s + 0.5f);
    if (ps < 2) ps = 2;
    DrawRectangleRec(r, P_LAVENDER);
    Rectangle board = { r.x + 22 * s, r.y + 18 * s, r.width * 0.48f, r.height - 36 * s };
    DrawRectangleRec(board, P_PLUM);
    DrawRectangleLinesEx(board, 2.0f * s, P_PLUM2);
    float cell = board.width / 10.0f;
    for (int y = 0; y < 20; y++) for (int x = 0; x < 10; x++) {
        DrawRectangleLinesEx((Rectangle){ board.x + x * cell, board.y + y * (board.height / 20.0f),
                                          cell, board.height / 20.0f }, 0.6f,
                             (Color){ 255, 255, 255, 14 });
    }

    static const unsigned char mini[20][10] = {
        {0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},
        {0,0,1,0,0,0,2,0,0,0},
        {0,1,1,1,0,2,2,2,0,0},
        {3,3,3,0,4,4,2,2,0,0},
        {3,0,3,3,4,4,4,2,5,5},
        {3,3,3,4,4,0,5,5,5,0}
    };
    Color cols[6] = { P_MINT, P_SKY, P_PEACH, P_BUTTER, P_LAVENDER, P_ROSE };
    for (int y = 0; y < 20; y++) for (int x = 0; x < 10; x++) {
        int v = mini[y][x];
        if (!v) continue;
        DrawRectangle((int)(board.x + x * cell + 1), (int)(board.y + y * board.height / 20.0f + 1),
                      (int)cell - 2, (int)(board.height / 20.0f) - 2, cols[v % 6]);
    }

    float ty = board.y + (3.0f + sinf(t * 1.3f)) * cell;
    float tx = board.x + 4.2f * cell;
    for (int i = 0; i < 3; i++)
        DrawRectangle((int)(tx + i * cell + 1), (int)ty + 1, (int)cell - 2, (int)cell - 2, P_MINT);
    DrawRectangle((int)(tx + cell + 1), (int)(ty + cell + 1), (int)cell - 2, (int)cell - 2, P_MINT);

    Rectangle side = { board.x + board.width + 18 * s, r.y + 24 * s,
                       r.width - board.width - 58 * s, r.height - 48 * s };
    DrawRectangleRec(side, P_CREAM);
    DrawRectangleLinesEx(side, 2.0f * s, P_PLUM2);
    text_px("NEXT", side.x + 8 * s, side.y + 8 * s, ps, P_PLUM2);
    Color next_cols[5] = { P_MINT, P_PEACH, P_SKY, P_BUTTER, P_LAVENDER };
    static const unsigned char mini_pieces[5][4][4] = {
        { {0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0} }, // I
        { {0,0,0,0}, {0,1,1,0}, {0,1,1,0}, {0,0,0,0} }, // O
        { {0,0,0,0}, {0,1,0,0}, {1,1,1,0}, {0,0,0,0} }, // T
        { {0,0,0,0}, {0,1,1,0}, {1,1,0,0}, {0,0,0,0} }, // S
        { {0,0,0,0}, {1,1,0,0}, {0,1,1,0}, {0,0,0,0} }  // Z
    };
    float pcell = 10.0f * s;
    for (int i = 0; i < 5; i++) {
        float px = side.x + (side.width - 4 * pcell) * 0.5f;
        float py = side.y + 32 * s + i * 44 * s;
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
            if (mini_pieces[i][y][x]) {
                DrawRectangle((int)(px + x * pcell + 1), (int)(py + y * pcell + 1),
                              (int)pcell - 2, (int)pcell - 2, next_cols[i]);
            }
        }
    }
    text_px("HOLD", side.x + 8 * s, side.y + side.height - (8 * ps + 10) * s, ps, P_PLUM2);
    Rectangle hp = { side.x + side.width - 30 * s, side.y + side.height - 28 * s,
                     20 * s, 20 * s };
    DrawRectangleRec(hp, P_ROSE);
    DrawRectangleLinesEx(hp, 1.0f, P_PLUM2);
}

static void make_sky_preview(void) {
    if (sky_preview_ok) return;
    sky_preview = LoadRenderTexture(960, 540);
    SetTextureFilter(sky_preview.texture, TEXTURE_FILTER_BILINEAR);
    GAME_SKYDRIFT.init();
    sky_kit_preview();
    BeginTextureMode(sky_preview);
    ClearBackground(C_BG);
    GAME_SKYDRIFT.draw();
    EndTextureMode();
    sky_preview_ok = true;
}

static void preview_brick(Rectangle r, float t, float s) {
    DrawRectangleRec(r, P_LAVENDER);
    for (int y = 0; y < 6; y++) for (int x = 0; x < 10; x++)
        DrawRectangle((int)(r.x + 18 * s + x * 22 * s), (int)(r.y + 15 * s + y * 12 * s),
                      (int)(20 * s), (int)(10 * s), (x + y) & 1 ? P_PEACH : P_MINT);
    DrawRectangle((int)(r.x + 48 * s), (int)(r.y + 92 * s), (int)(60 * s), (int)(6 * s), P_CREAM);
    DrawCircleV((Vector2){ r.x + 78 * s, r.y + 84 * s }, 4 * s, P_BUTTER);
    text_px("BREAKOUT", r.x + 12 * s, r.y + 10 * s, 2, P_PLUM);
}

static void preview_rock(Rectangle r, float t, float s) {
    DrawRectangleRec(r, P_PLUM);
    for (int i = 0; i < 24; i++) DrawRectangle((int)(r.x + (i * 53) % (int)r.width),
        (int)(r.y + (i * 37) % (int)r.height), 2, 2, (Color){ 255, 248, 238, 80 });
    DrawCircleLines((int)(r.x + r.width * 0.24f), (int)(r.y + r.height * 0.38f), 16 * s, P_MINT);
    DrawCircleLines((int)(r.x + r.width * 0.66f), (int)(r.y + r.height * 0.28f), 10 * s, P_SKY);
    DrawCircleLines((int)(r.x + r.width * 0.76f), (int)(r.y + r.height * 0.62f), 20 * s, P_PEACH);
    DrawTriangle((Vector2){ r.x + r.width * 0.5f, r.y + r.height * 0.78f },
                 (Vector2){ r.x + r.width * 0.44f, r.y + r.height * 0.9f },
                 (Vector2){ r.x + r.width * 0.56f, r.y + r.height * 0.9f }, P_CREAM);
    text_px("ROCK STORM", r.x + 12 * s, r.y + 10 * s, 2, P_CREAM);
}

static void preview_invaders(Rectangle r, float t, float s) {
    DrawRectangleRec(r, P_PLUM);
    for (int y = 0; y < 3; y++) for (int x = 0; x < 6; x++) {
        float ix = r.x + r.width * 0.18f + x * 34 * s;
        float iy = r.y + r.height * 0.16f + y * 23 * s;
        DrawRectangle((int)ix, (int)iy, (int)(18 * s), (int)(10 * s), y ? P_MINT : P_ROSE);
        DrawRectangle((int)(ix + 4 * s), (int)(iy + 10 * s), (int)(10 * s), (int)(4 * s), y ? P_MINT : P_ROSE);
    }
    DrawRectangle((int)(r.x + r.width * 0.42f), (int)(r.y + r.height * 0.82f), (int)(34 * s), (int)(5 * s), P_CREAM);
    DrawRectangle((int)(r.x + r.width * 0.48f), (int)(r.y + r.height * 0.78f), (int)(3 * s), (int)(7 * s), P_BUTTER);
    text_px("INVADERS", r.x + 12 * s, r.y + 10 * s, 2, P_CREAM);
}

static void preview_merge(Rectangle r, float t, float s) {
    DrawRectangleRec(r, P_LAVENDER);
    float cell = 44 * s, gap = 5 * s;
    float ox = r.x + (r.width - 4 * cell - 3 * gap) * 0.5f;
    float oy = r.y + (r.height - 4 * cell - 3 * gap) * 0.5f;
    Color c[4] = { P_CREAM, P_BUTTER, P_PEACH, P_ROSE };
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
        DrawRectangle((int)(ox + x * (cell + gap)), (int)(oy + y * (cell + gap)),
                      (int)cell, (int)cell, c[(x + y) & 3]);
        if ((x + y) % 3 == 0) c_text_center_scale("2", ox + x * (cell + gap) + cell * 0.5f,
            oy + y * (cell + gap) + 15 * s, 2, P_PLUM);
    }
    text_px("NUMBER MERGE", r.x + 12 * s, r.y + 10 * s, 2, P_PLUM);
}

static void preview_mine(Rectangle r, float t, float s) {
    DrawRectangleRec(r, P_LAVENDER);
    float cell = 28 * s, ox = r.x + (r.width - 7 * cell) * 0.5f, oy = r.y + 30 * s;
    for (int y = 0; y < 7; y++) for (int x = 0; x < 7; x++) {
        DrawRectangle((int)(ox + x * cell), (int)(oy + y * cell), (int)cell - 1, (int)cell - 1,
                      (x + y) & 1 ? P_MINT : P_SKY);
        if ((x * 3 + y) % 5 == 0) c_text_center_scale("1", ox + x * cell + cell * 0.5f,
            oy + y * cell + 7 * s, 2, P_PLUM);
    }
    text_px("F", ox + 2 * cell, oy + 2 * cell, 3, P_ROSE);
    text_px("MINEFIELD", r.x + 12 * s, r.y + 10 * s, 2, P_PLUM);
}

static void preview_blackjack(Rectangle r, float t, float s) {
    DrawRectangleRec(r, P_SAGE);
    DrawRectangle((int)(r.x + 40 * s), (int)(r.y + 40 * s), (int)(60 * s), (int)(84 * s), P_CREAM);
    DrawRectangle((int)(r.x + 70 * s), (int)(r.y + 60 * s), (int)(60 * s), (int)(84 * s), P_PEACH);
    c_text_scale("A", r.x + 50 * s, r.y + 48 * s, 4, P_ROSE);
    c_text_scale("K", r.x + 80 * s, r.y + 68 * s, 4, P_PLUM);
    DrawCircleV((Vector2){ r.x + 190 * s, r.y + 72 * s }, 18 * s, P_BUTTER);
    DrawCircleV((Vector2){ r.x + 190 * s, r.y + 72 * s }, 12 * s, P_PEACH);
    text_px("BLACKJACK", r.x + 12 * s, r.y + 10 * s, 2, P_PLUM);
}

static void preview_hopper(Rectangle r, float t, float s) {
    DrawRectangleRec(r, P_SKY);
    for (int i = 0; i < 3; i++) {
        DrawRectangle((int)r.x, (int)(r.y + 30 * s + i * 28 * s), (int)r.width, (int)(22 * s),
                      i == 1 ? P_PLUM : P_CREAM2);
        for (int k = 0; k < 3; k++)
            DrawRectangle((int)(r.x + 30 * s + k * 90 * s + (int)(t * 12 * s)), (int)(r.y + 35 * s + i * 28 * s),
                          (int)(36 * s), (int)(14 * s), i == 1 ? P_PEACH : P_MINT);
    }
    DrawRectangle((int)(r.x + r.width * 0.48f), (int)(r.y + 112 * s), (int)(14 * s), (int)(14 * s), P_SAGE);
    text_px("ROAD HOPPER", r.x + 12 * s, r.y + 10 * s, 2, P_PLUM);
}

static void preview_gem(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    DrawRectangleRec(r, P_CREAM2);
    Color gc[6] = { P_MINT, P_PEACH, P_BUTTER, P_SKY, P_LAVENDER, P_ROSE };
    float cell = 28 * ps;
    float ox = r.x + (r.width - 8 * cell) * 0.5f, oy = r.y + 34 * ps;
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
        Color c = gc[(x * 2 + y * 3) % 6];
        float cx = ox + x * cell, cy = oy + y * cell;
        DrawRectangle((int)cx + 1, (int)cy + 1, (int)cell - 2, (int)cell - 2,
                      (Color){ 235, 219, 201, 255 });
        if ((x + y) & 1) c_circle(cx + cell * 0.5f, cy + cell * 0.5f, cell * 0.28f, c);
        else {
            DrawTriangle((Vector2){ cx + cell * 0.5f, cy + 0.14f * cell },
                         (Vector2){ cx + cell - 0.18f * cell, cy + cell * 0.5f },
                         (Vector2){ cx + cell * 0.5f, cy + cell - 0.14f * cell }, c);
            DrawTriangle((Vector2){ cx + cell * 0.5f, cy + 0.14f * cell },
                         (Vector2){ cx + 0.18f * cell, cy + cell * 0.5f },
                         (Vector2){ cx + cell * 0.5f, cy + cell - 0.14f * cell }, c);
        }
    }
    int sx = (int)(t * 1.2f), sy = (int)(t * 0.7f);
    c_rect_lines(ox + (sx % 7) * cell, oy + (sy % 7) * cell, cell, cell, 2 * ps, P_PLUM);
    text_px("GEM SWAP", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
}
static void preview_lights(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    DrawRectangleRec(r, P_LAVENDER);
    float cell = 44 * ps;
    float ox = r.x + (r.width - 5 * cell) * 0.5f, oy = r.y + 42 * ps;
    for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) {
        bool lit = ((x + 1) * (y + 2) + (int)t) % 7 < 3;
        DrawRectangle((int)(ox + x * cell) + (int)(3 * ps), (int)(oy + y * cell) + (int)(3 * ps),
                      (int)cell - (int)(6 * ps), (int)cell - (int)(6 * ps), lit ? P_BUTTER : P_PLUM2);
        if (lit) c_circle(ox + x * cell + cell * 0.5f, oy + y * cell + cell * 0.5f,
                          cell * 0.22f, P_CREAM);
    }
    c_rect_lines(ox + 2 * cell, oy + 2 * cell, cell, cell, 3 * ps, P_ROSE);
    text_px("LIGHTS OUT", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
}
static void preview_simon(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    DrawRectangleRec(r, P_CREAM2);
    Color sc[4] = { P_MINT, P_PEACH, P_BUTTER, P_SKY };
    float pw = 126 * ps, ph = 90 * ps, gap = 8 * ps;
    float ox = r.x + (r.width - 2 * pw - gap) * 0.5f;
    float oy = r.y + 48 * ps;
    int step = (int)(t * 1.6f) & 3;
    c_rect(ox - 8 * ps, oy - 8 * ps, 2 * pw + gap + 16 * ps, 2 * ph + gap + 16 * ps, P_CREAM);
    c_rect_lines(ox - 8 * ps, oy - 8 * ps, 2 * pw + gap + 16 * ps, 2 * ph + gap + 16 * ps,
                 2 * ps, P_PLUM);
    for (int q = 0; q < 4; q++) {
        float qx = ox + (q & 1) * (pw + gap);
        float qy = oy + (q >> 1) * (ph + gap);
        bool lit = q == step;
        c_rect(qx, qy, pw, ph, sc[q]);
        if (lit) {
            c_rect(qx + 3 * ps, qy + 3 * ps, pw - 6 * ps, ph - 6 * ps,
                   (Color){ 255, 248, 238, 85 });
            c_rect_lines(qx + 3 * ps, qy + 3 * ps, pw - 6 * ps, ph - 6 * ps, 2 * ps, P_CREAM);
        }
        c_rect_lines(qx, qy, pw, ph, 2 * ps, lit ? P_CREAM : P_PLUM);
        float cx = qx + pw * 0.5f, cy = qy + ph * 0.5f;
        Color ink = lit ? P_PLUM : P_CREAM;
        if (q == 0) DrawTriangle((Vector2){ cx, cy - 12 * ps }, (Vector2){ cx + 14 * ps, cy + 10 * ps },
                                 (Vector2){ cx - 14 * ps, cy + 10 * ps }, ink);
        else if (q == 1) c_circle(cx, cy, 13 * ps, ink);
        else if (q == 2) c_rect(cx - 12 * ps, cy - 12 * ps, 24 * ps, 24 * ps, ink);
        else DrawPoly((Vector2){ cx, cy }, 4, 15 * ps, 45, ink);
    }
    text_px("SIMON SAYS", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
}
static void preview_sokoban(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    DrawRectangleRec(r, P_CREAM2);
    float cell = 30 * ps;
    float ox = r.x + (r.width - 8 * cell) * 0.5f, oy = r.y + 32 * ps;
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
        bool border = x == 0 || y == 0 || x == 7 || y == 7;
        c_rect(ox + x * cell, oy + y * cell, cell, cell,
               border ? P_LAVENDER : ((x + y) & 1 ? P_CREAM2 : (Color){ 240, 227, 211, 255 }));
        if (border) {
            c_rect(ox + x * cell + 2 * ps, oy + y * cell + cell - 6 * ps, cell - 4 * ps, 4 * ps, P_PLUM2);
            c_rect(ox + x * cell + 3 * ps, oy + y * cell + 3 * ps, 4 * ps, 3 * ps, P_CREAM);
        }
    }
    float tx = ox + 3 * cell + cell * 0.5f, ty = oy + 2 * cell + cell * 0.5f;
    c_circle(tx, ty, 9 * ps, P_MINT);
    c_rect(ox + 2 * cell + 5 * ps, oy + 2 * cell + 5 * ps, cell - 10 * ps, cell - 10 * ps, P_PEACH);
    c_rect_lines(ox + 2 * cell + 5 * ps, oy + 2 * cell + 5 * ps, cell - 10 * ps, cell - 10 * ps, 2 * ps, P_PLUM);
    float kx = ox + 4 * cell + cell * 0.5f, ky = oy + 4 * cell + cell * 0.5f;
    c_circle(kx, ky, 11 * ps, P_SAGE);
    c_circle(kx - 3 * ps, ky - 2 * ps, 2 * ps, P_CREAM);
    c_circle(kx + 3 * ps, ky - 2 * ps, 2 * ps, P_CREAM);
    c_rect(kx - 4 * ps, ky + 4 * ps, 2 * ps, 2 * ps, P_ROSE);
    c_rect(kx + 2 * ps, ky + 4 * ps, 2 * ps, 2 * ps, P_ROSE);
    text_px("BOX PUSH", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
}
static void preview_jump(Rectangle r, float t, float s) {
    DrawRectangleRec(r, P_LAVENDER);
    for (int i = 0; i < 8; i++) {
        float k = (float)i / 8.0f;
        c_rect(r.x, r.y + r.height * k, r.width, r.height * 0.16f, lerp_color(P_LAVENDER, P_PEACH, k));
    }
    c_circle(r.x + r.width * 0.78f, r.y + 46 * s, 22 * s, P_BUTTER);
    c_circle(r.x + r.width * 0.78f - 6 * s, r.y + 40 * s, 8 * s, (Color){ 255, 235, 185, 255 });
    float gy = r.y + r.height - 46 * s;
    float ay = gy - 76 * s;
    float by = gy - 152 * s;
    c_rect(r.x, gy, r.width, 46 * s, P_LAVENDER);
    c_rect(r.x, gy, r.width, 5 * s, P_CREAM);
    c_rect(r.x + 34 * s, ay, 210 * s, 22 * s, P_LAVENDER);
    c_rect(r.x + 34 * s, ay, 210 * s, 5 * s, P_CREAM);
    c_rect(r.x + r.width - 246 * s, by, 200 * s, 22 * s, P_LAVENDER);
    c_rect(r.x + r.width - 246 * s, by, 200 * s, 5 * s, P_CREAM);

    float hop = fabsf(sinf(t * 3.2f)) * 12 * s;
    float jx = r.x + 100 * s, jy = ay - 26 * s - hop;
    c_rect(jx, jy, 18 * s, 26 * s, P_SAGE);
    c_rect(jx + 2 * s, jy - 6 * s, 14 * s, 8 * s, P_MINT);
    c_rect(jx + 4 * s, jy + 5 * s, 3 * s, 3 * s, P_CREAM);
    c_rect(jx + 11 * s, jy + 5 * s, 3 * s, 3 * s, P_CREAM);
    c_rect(jx + 6 * s, jy + 17 * s, 6 * s, 3 * s, P_ROSE);
    c_rect(jx - 2 * s, jy + 22 * s, 5 * s, 4 * s, P_PLUM2);
    c_rect(jx + 15 * s, jy + 22 * s, 5 * s, 4 * s, P_PLUM2);

    for (int i = 0; i < 3; i++) {
        float cx = r.x + (300 + i * 54) * s;
        float cy = gy - (96 + i * 28) * s;
        c_circle(cx, cy, 8 * s, P_BUTTER);
        c_circle(cx, cy, 3 * s, P_CREAM);
    }

    float dx = r.x + r.width - 96 * s;
    c_rect(dx, by - 56 * s, 34 * s, 56 * s, P_PLUM);
    c_rect(dx + 5 * s, by - 51 * s, 24 * s, 48 * s, P_CREAM);
    c_rect(dx + 5 * s, by - 51 * s, 24 * s, 6 * s, P_PEACH);
    c_circle(dx + 23 * s, by - 27 * s, 3 * s, P_BUTTER);

    c_rect(r.x + 260 * s, gy - 12 * s, 8 * s, 12 * s, P_SAGE);
    c_circle(r.x + 264 * s, gy - 16 * s, 8 * s, P_MINT);
    c_rect(r.x + 560 * s, gy - 10 * s, 6 * s, 10 * s, P_SAGE);
    c_circle(r.x + 563 * s, gy - 14 * s, 7 * s, P_ROSE);
    text_px("JUMP KID", r.x + 12 * s, r.y + 10 * s, 2, P_PLUM);
}

static void preview_star(Rectangle r, float t, float s) {
    DrawRectangleRec(r, P_PLUM);
    DrawRectangle((int)r.x, (int)r.y, (int)r.width, (int)(70 * s), (Color){ 76, 59, 84, 255 });
    for (int i = 0; i < 34; i++) {
        float sx = r.x + (float)((i * 67) % 460) * s;
        float sy = r.y + fmodf((float)((i * 41) % 270) + t * (8 + i % 20), 270.0f) * s;
        c_rect(sx, sy, (i % 4 == 0 ? 2 : 1) * s, (i % 4 == 0 ? 2 : 1) * s,
               i % 5 == 0 ? P_BUTTER : P_CREAM);
    }
    float sx = r.x + r.width * 0.5f + sinf(t * 1.8f) * 40 * s;
    float sy = r.y + r.height - 54 * s;
    c_rect(sx - 6 * s, sy, 12 * s, 8 * s, P_MINT);
    c_rect(sx - 3 * s, sy - 7 * s, 6 * s, 9 * s, P_SAGE);
    c_rect(sx - 1 * s, sy + 8 * s, 2 * s, 6 * s, P_BUTTER);
    for (int i = 0; i < 4; i++) {
        c_circle(sx, sy - (14 + i * 22) * s, 1.5f * s, P_CREAM);
        c_circle(r.x + (70 + i * 80) * s, r.y + (50 + (int)(t * 18 + i * 19) % 80) * s,
                 3 * s, P_ROSE);
    }
    c_circle(r.x + 90 * s, r.y + 44 * s, 12 * s, (Color){ 190, 174, 221, 60 });
    text_px("STAR SWARM", r.x + 12 * s, r.y + 10 * s, 2, P_CREAM);
}

static void preview_dig(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    DrawRectangleRec(r, P_PEACH);
    float cell = 30 * ps;
    float ox = r.x + (r.width - 16 * cell) * 0.5f, oy = r.y + 30 * ps;
    for (int y = 0; y < 7; y++) for (int x = 0; x < 16; x++) {
        float cx = ox + x * cell, cy = oy + y * cell;
        bool tunnel = ((x * 3 + y * 5) % 11 == 0) || (y == 6 && x > 2 && x < 9);
        if (tunnel) {
            c_rect(cx, cy, cell, cell, P_CREAM2);
            c_rect(cx + 2 * ps, cy + 2 * ps, cell - 4 * ps, cell - 4 * ps, (Color){ 240, 227, 211, 255 });
        } else {
            c_rect(cx, cy, cell, cell, P_PEACH);
            c_rect(cx + 4 * ps, cy + 5 * ps, 2 * ps, 2 * ps, (Color){ 244, 177, 155, 255 });
            c_rect(cx + 19 * ps, cy + 17 * ps, 2 * ps, 2 * ps, (Color){ 244, 177, 155, 255 });
        }
        if ((x * 7 + y * 3) % 23 == 5) {
            c_circle(cx + cell * 0.5f, cy + cell * 0.5f, 7 * ps, P_MINT);
            c_circle(cx + cell * 0.5f - 2 * ps, cy + cell * 0.5f - 2 * ps, 2 * ps, P_CREAM);
        }
        if ((x * 5 + y * 7) % 19 == 2) {
            c_rect(cx + 2 * ps, cy + 2 * ps, cell - 4 * ps, cell - 4 * ps, P_PLUM2);
            c_rect(cx + 4 * ps, cy + 4 * ps, cell - 8 * ps, cell - 10 * ps, P_LAVENDER);
        }
    }
    float px = ox + 3.5f * cell, py = oy + 5.5f * cell;
    c_circle(px, py, 10 * ps, P_SAGE);
    c_rect(px - 6 * ps, py - 10 * ps, 12 * ps, 6 * ps, P_BUTTER);
    c_rect(px - 3 * ps, py - 3 * ps, 2 * ps, 2 * ps, P_CREAM);
    c_rect(px + 2 * ps, py - 3 * ps, 2 * ps, 2 * ps, P_CREAM);
    text_px("GARDEN DIG", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
}
static void preview_racer(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    DrawRectangleRec(r, P_MINT);
    for (int y = 0; y < (int)r.height; y += (int)(26 * ps)) {
        if ((y / (int)(26 * ps)) & 1) c_rect(r.x, r.y + y, r.width, 27 * ps, P_SAGE);
    }
    float cx = r.x + r.width * 0.5f + sinf(t * 0.7f) * 55 * ps;
    DrawRectangle((int)(cx - 155 * ps), (int)r.y, (int)(310 * ps), (int)r.height, P_PLUM2);
    for (int y = 0; y < (int)r.height; y += 5) {
        float yy = fmodf(y + t * 110 * ps, 44 * ps);
        c_rect(cx - 1, r.y + yy, 3, 16 * ps, (Color){ 245, 226, 160, 200 });
        c_rect(cx - 76 * ps, r.y + yy, 3, 16 * ps, (Color){ 245, 226, 160, 200 });
        c_rect(cx + 73 * ps, r.y + yy, 3, 16 * ps, (Color){ 245, 226, 160, 200 });
    }
    c_rect(cx - 155 * ps, r.y, 5 * ps, r.height, P_CREAM);
    c_rect(cx + 150 * ps, r.y, 5 * ps, r.height, P_CREAM);
    float py = r.y + r.height - 48 * ps;
    c_rect(cx - 13 * ps, py, 26 * ps, 40 * ps, P_ROSE);
    c_rect(cx - 9 * ps, py + 6 * ps, 18 * ps, 8 * ps, P_CREAM);
    c_rect(cx - 10 * ps, py + 24 * ps, 20 * ps, 5 * ps, (Color){ 61, 47, 66, 60 });
    float tx = cx - 76 * ps, ty = r.y + 50 * ps + sinf(t * 2) * 6 * ps;
    c_rect(tx - 10 * ps, ty, 20 * ps, 32 * ps, P_PEACH);
    c_rect(tx - 6 * ps, ty + 5 * ps, 12 * ps, 7 * ps, P_CREAM);
    for (int i = 0; i < 4; i++) c_circle(r.x + (40 + i * 110 + (int)(t * 8)) * ps, r.y + 18 * ps, 3 * ps, P_BUTTER);
    text_px("TURBO LANE", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
}
static void preview_sudoku(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    DrawRectangleRec(r, P_LAVENDER);
    float cell = 26 * ps;
    float ox = r.x + (r.width - 9 * cell) * 0.5f, oy = r.y + 32 * ps;
    c_rect(ox - 4 * ps, oy - 4 * ps, 9 * cell + 8 * ps, 9 * cell + 8 * ps, P_CREAM);
    for (int y = 0; y < 9; y++) for (int x = 0; x < 9; x++) {
        c_rect(ox + x * cell, oy + y * cell, cell, cell, P_CREAM);
        int v = (x * 3 + y * 5 + x * y) % 9 + 1;
        if ((x * 7 + y * 3) % 5 < 2) c_text_center_scale(TextFormat("%d", v),
            ox + x * cell + cell * 0.5f, oy + y * cell + 5 * ps, (int)(1.2f * ps + 0.5f), P_SKY);
    }
    for (int i = 0; i <= 9; i++) {
        float w = i % 3 == 0 ? 3 * ps : 1.2f * ps;
        c_rect(ox + i * cell - w * 0.5f, oy, w, 9 * cell, i % 3 == 0 ? P_PLUM : P_LAVENDER);
        c_rect(ox, oy + i * cell - w * 0.5f, 9 * cell, w, i % 3 == 0 ? P_PLUM : P_LAVENDER);
    }
    c_rect_lines(ox + 4 * cell, oy + 4 * cell, cell, cell, 2.5f * ps, P_ROSE);
    text_px("NUMBER GRID", r.x + 12 * ps, r.y + 8 * ps, 2, P_PLUM);
}
static void preview_tower(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    float ox0 = r.x + (r.width - 480 * ps) * 0.5f;
    DrawRectangleRec(r, P_MINT);
    for (int y = 0; y < 9; y++) for (int x = 0; x < 12; x++)
        c_rect(ox0 + x * 30 * ps, r.y + y * 30 * ps, 30 * ps, 30 * ps,
               (x + y) & 1 ? P_MINT : P_SAGE);
    for (int i = 0; i < 5; i++)
        c_rect(ox0 + (1 + i) * 30 * ps, r.y + 30 * ps, 30 * ps, 30 * ps, P_CREAM2);
    for (int i = 0; i < 7; i++)
        c_rect(ox0 + (5 + i) * 30 * ps, r.y + 150 * ps, 30 * ps, 30 * ps, P_CREAM2);
    for (int i = 0; i < 4; i++)
        c_rect(ox0 + (5 + i) * 30 * ps, r.y + (5 + i) * 30 * ps, 30 * ps, 30 * ps, P_CREAM2);
    float tx[3] = { 200, 290, 140 }, ty[3] = { 90, 170, 190 };
    for (int i = 0; i < 3; i++) {
        c_rect(ox0 + tx[i] * ps - 10 * ps, r.y + ty[i] * ps - 10 * ps, 20 * ps, 20 * ps, P_LAVENDER);
        c_rect_lines(ox0 + tx[i] * ps - 10 * ps, r.y + ty[i] * ps - 10 * ps, 20 * ps, 20 * ps, 1 * ps, P_PLUM2);
        c_circle(ox0 + tx[i] * ps, r.y + ty[i] * ps - 2 * ps, 6 * ps,
                 i == 0 ? P_BUTTER : i == 1 ? P_PEACH : P_SKY);
        if (i == 0) c_line(ox0 + tx[i] * ps, r.y + ty[i] * ps - 2 * ps,
                           ox0 + (tx[i] + 18) * ps, r.y + (ty[i] - 14) * ps, P_PLUM2);
    }
    for (int i = 0; i < 4; i++) {
        float ex = ox0 + (120 + i * 30) * ps, ey = r.y + (100 + sinf(t * 2 + i) * 5) * ps;
        c_circle(ex, ey, 6 * ps, P_ROSE);
        c_rect(ex - 6 * ps, ey - 11 * ps, 12 * ps, 3 * ps, P_PLUM2);
    }
    float panel = ox0 + 360 * ps;
    c_rect(panel, r.y, 120 * ps, r.height, P_CREAM);
    c_rect(panel, r.y, 2 * ps, r.height, P_PLUM);
    c_text_scale("TOWERS", panel + 10 * ps, r.y + 10 * ps, 2, P_PLUM);
    const char *names[3] = { "ARROW", "SPLASH", "FROST" };
    const int costs[3] = { 50, 80, 60 };
    for (int i = 0; i < 3; i++) {
        float bx = panel + 8 * ps, by = r.y + (48 + i * 58) * ps;
        c_rect(bx, by, 104 * ps, 52 * ps, i == 0 ? P_PEACH : P_CREAM2);
        c_rect_lines(bx, by, 104 * ps, 52 * ps, 1.5f * ps, P_PLUM2);
        c_circle(bx + 20 * ps, by + 26 * ps, 9 * ps, P_LAVENDER);
        c_circle(bx + 20 * ps, by + 25 * ps, 5 * ps,
                 i == 0 ? P_BUTTER : i == 1 ? P_PEACH : P_SKY);
        c_text_scale(names[i], bx + 34 * ps, by + 8 * ps, 2, P_PLUM);
        c_text_scale(TextFormat("%d", costs[i]), bx + 34 * ps, by + 28 * ps, 1, P_ROSE);
    }
    text_px("TINY TOWERS", ox0 + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
}
static void preview_new(Rectangle r, float t, float s, int k) {
    (void)s;
    float ps = r.height / 270.0f;
    float cell = 24 * ps;
    if (k == 0) { // checkers
        DrawRectangleRec(r, P_CREAM2);
        float ox = r.x + (r.width - 8 * cell) * 0.5f, oy = r.y + 30 * ps;
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
            c_rect(ox + x * cell, oy + y * cell, cell, cell, (x + y) & 1 ? P_PLUM2 : P_CREAM);
            if ((x + y) & 1 && ((x + y) % 3 == 0))
                c_circle(ox + x * cell + cell * 0.5f, oy + y * cell + cell * 0.5f, cell * 0.34f,
                         y < 4 ? P_CREAM : P_ROSE);
        }
        c_rect_lines(ox + 3 * cell, oy + 5 * cell, cell, cell, 2 * ps, P_MINT);
        text_px("CROWN CHASE", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 1) { // reversi
        DrawRectangleRec(r, P_SAGE);
        float ox = r.x + (r.width - 8 * cell) * 0.5f, oy = r.y + 30 * ps;
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
            c_rect(ox + x * cell, oy + y * cell, cell, cell, P_MINT);
            c_rect_lines(ox + x * cell, oy + y * cell, cell, cell, 1, (Color){ 61, 47, 66, 40 });
        }
        int dx[8] = { 2, 5, 3, 4, 2, 5, 1, 6 }, dy[8] = { 2, 2, 3, 4, 5, 5, 1, 6 };
        for (int i = 0; i < 8; i++)
            c_circle(ox + dx[i] * cell + cell * 0.5f, oy + dy[i] * cell + cell * 0.5f,
                     cell * 0.34f, i & 1 ? P_PLUM : P_CREAM);
        c_circle(ox + 2.5f * cell, oy + 4.5f * cell, cell * 0.6f, (Color){ 61, 47, 66, 60 });
        text_px("FLIP FIELD", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 2) { // connect
        DrawRectangleRec(r, P_LAVENDER);
        cell = 28 * ps;
        float ox = r.x + (r.width - 7 * cell) * 0.5f, oy = r.y + 30 * ps;
        c_rect(ox - 6 * ps, oy - 6 * ps, 7 * cell + 12 * ps, 6 * cell + 12 * ps, P_SKY);
        for (int x = 0; x < 7; x++) for (int y = 0; y < 6; y++) {
            c_circle(ox + x * cell + cell * 0.5f, oy + y * cell + cell * 0.5f, cell * 0.38f, P_CREAM2);
            c_circle(ox + x * cell + cell * 0.5f, oy + y * cell + cell * 0.5f, cell * 0.3f, P_LAVENDER);
        }
        for (int i = 0; i < 4; i++)
            c_circle(ox + (2 + i) * cell + cell * 0.5f, oy + 5.5f * cell, cell * 0.3f, P_ROSE);
        text_px("FOUR DROP", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 3) { // sea search
        DrawRectangleRec(r, P_LAVENDER);
        cell = 19 * ps;
        float bw = 8 * cell;
        float ox = r.x + (r.width - 2 * bw - 30 * ps) * 0.5f, oy = r.y + 36 * ps;
        for (int b = 0; b < 2; b++) {
            float bx = ox + b * (bw + 30 * ps);
            c_rect(bx - 3 * ps, oy - 3 * ps, bw + 6 * ps, bw + 6 * ps, P_CREAM);
            for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
                c_rect(bx + x * cell, oy + y * cell, cell, cell,
                       (x + y) & 1 ? P_SKY : P_LAVENDER);
                if ((x * 3 + y * 5 + b) % 11 == 0) c_circle(bx + x * cell + cell * 0.5f,
                    oy + y * cell + cell * 0.5f, cell * 0.18f, P_CREAM);
                if ((x * 7 + y * 3 + b) % 13 == 0) {
                    c_rect(bx + x * cell + cell * 0.25f, oy + y * cell + cell * 0.4f,
                           cell * 0.5f, 2 * ps, P_ROSE);
                    c_rect(bx + x * cell + cell * 0.45f, oy + y * cell + cell * 0.2f,
                           2 * ps, cell * 0.6f, P_ROSE);
                }
            }
        }
        c_text_center("YOURS", ox + bw * 0.5f, r.y + 24 * ps, 8, P_PLUM);
        c_text_center("ENEMY", ox + bw + 30 * ps + bw * 0.5f, r.y + 24 * ps, 8, P_PLUM);
        text_px("SEA SEARCH", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 4) { // minesweeper xl
        DrawRectangleRec(r, P_LAVENDER);
        cell = 12 * ps;
        float ox = r.x + (r.width - 16 * cell) * 0.5f, oy = r.y + 34 * ps;
        for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
            c_rect(ox + x * cell, oy + y * cell, cell - 1, cell - 1,
                   (x + y) & 1 ? P_MINT : P_SKY);
            if ((x * 7 + y * 5) % 37 == 0) c_circle(ox + x * cell + cell * 0.5f,
                oy + y * cell + cell * 0.5f, cell * 0.25f, P_PLUM);
            if ((x * 5 + y * 3) % 41 == 0) c_rect(ox + x * cell + cell * 0.3f,
                oy + y * cell + cell * 0.2f, cell * 0.4f, cell * 0.4f, P_ROSE);
        }
        text_px("DEEP FIELD", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 5) { // poker dice
        DrawRectangleRec(r, P_CREAM2);
        float d = 46 * ps;
        float ox = r.x + (r.width - 5 * d - 4 * 10 * ps) * 0.5f, oy = r.y + 60 * ps;
        for (int i = 0; i < 5; i++) {
            float x = ox + i * (d + 10 * ps);
            c_rect(x, oy, d, d, P_CREAM);
            c_rect_lines(x, oy, d, d, (i == 1 ? 3 : 1) * ps, i == 1 ? P_ROSE : P_PLUM2);
            int v = 1 + i;
            int px = (int)(x + d * 0.22f), py = (int)(oy + d * 0.22f);
            int pip = (int)(d * 0.14f), step = (int)(d * 0.26f);
            int a[9] = { 0 };
            if (v == 1) a[4] = 1;
            if (v == 2) { a[0] = 1; a[8] = 1; }
            if (v == 3) { a[0] = 1; a[4] = 1; a[8] = 1; }
            if (v == 4) { a[0] = a[2] = a[6] = a[8] = 1; }
            if (v == 5) { a[0] = a[2] = a[4] = a[6] = a[8] = 1; }
            for (int q = 0; q < 9; q++) if (a[q])
                c_circle(px + (q % 3) * step, py + (q / 3) * step, pip, P_PLUM);
        }
        text_px("POKER DICE", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 6) { // word hunt
        DrawRectangleRec(r, P_LAVENDER);
        cell = 24 * ps;
        float ox = r.x + 20 * ps, oy = r.y + 34 * ps;
        const char *letters = "PASTELARC";
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
            c_rect(ox + x * cell, oy + y * cell, cell, cell,
                   (x + y) & 1 ? P_CREAM2 : P_CREAM);
            c_text_center_scale(TextFormat("%c", letters[(x * 3 + y * 5) % 9]),
                ox + x * cell + cell * 0.5f, oy + y * cell + 4 * ps, 2, P_PLUM);
        }
        for (int x = 0; x < 6; x++) c_rect(ox + x * cell, oy + 2 * cell, cell, cell, P_BUTTER);
        c_text_scale("WORD HUNT", r.x + r.width - 150 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 7) { // nonogram
        DrawRectangleRec(r, P_LAVENDER);
        cell = 20 * ps;
        float ox = r.x + (r.width - 10 * cell) * 0.5f, oy = r.y + 40 * ps;
        for (int y = 0; y < 10; y++) for (int x = 0; x < 10; x++) {
            c_rect(ox + x * cell, oy + y * cell, cell, cell,
                   ((x * 3 + y * 5) % 7 < 3) ? P_PLUM : P_CREAM);
            c_rect_lines(ox + x * cell, oy + y * cell, cell, cell, 1, (Color){ 61, 47, 66, 40 });
        }
        for (int x = 0; x < 10; x += 2) c_text_center_scale("2", ox + x * cell + cell * 0.5f,
            oy - 10 * ps, 1, P_PLUM);
        text_px("PIXEL NONOGRAM", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 8) { // hearts
        DrawRectangleRec(r, P_SAGE);
        float w = 42 * ps, h = 58 * ps;
        float ox = r.x + (r.width - 5 * w - 4 * 10 * ps) * 0.5f, oy = r.y + 50 * ps;
        int ids[5] = { 12, 13, 26, 39, 25 };
        for (int i = 0; i < 5; i++) {
            float x = ox + i * (w + 10 * ps);
            card_draw(x, oy + (i & 1) * 8 * ps, w, h, ids[i], true);
        }
        text_px("HEART TRICK", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 9) { // pyramid
        DrawRectangleRec(r, P_SAGE);
        float w = 34 * ps, h = 46 * ps;
        int ids[7] = { 0, 1, 2, 3, 4, 5, 6 };
        for (int row = 0; row < 4; row++) for (int col = 0; col <= row; col++) {
            float x = r.x + r.width * 0.5f - (row + 1) * w * 0.5f + col * w;
            float y = r.y + 42 * ps + row * 24 * ps;
            card_draw(x, y, w, h, ids[(row + col) % 7], true);
        }
        text_px("PAIR PYRAMID", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 10) {
        DrawRectangleRec(r, P_SKY);
        for (int i = 0; i < 12; i++) c_rect(r.x, r.y + (60 + i * 18) * ps, r.width, 19 * ps,
                                            i & 1 ? (Color){ 155, 207, 207, 255 } : P_SKY);
        float bx = r.x + r.width * 0.5f, by = r.y + 44 * ps;
        c_rect(bx - 34 * ps, by, 68 * ps, 14 * ps, P_PEACH);
        c_rect(bx - 2 * ps, by - 30 * ps, 3 * ps, 30 * ps, P_PLUM2);
        c_rect(bx, by - 28 * ps, 22 * ps, 14 * ps, P_CREAM);
        c_line(bx, by + 14 * ps, bx, by + 150 * ps, P_CREAM);
        c_circle(bx, by + 150 * ps, 4 * ps, P_CREAM);
        for (int i = 0; i < 4; i++) {
            float fx = r.x + (120 + i * 110) * ps, fy = r.y + (120 + (i % 2) * 40) * ps;
            c_circle(fx, fy, 7 * ps, i & 1 ? P_ROSE : P_BUTTER);
            DrawTriangle((Vector2){ fx - 7 * ps, fy }, (Vector2){ fx - 14 * ps, fy - 6 * ps },
                         (Vector2){ fx - 14 * ps, fy + 6 * ps }, i & 1 ? P_ROSE : P_BUTTER);
        }
        text_px("TINY CATCH", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 11) {
        DrawRectangleRec(r, P_LAVENDER);
        for (int i = 0; i < 8; i++)
            c_rect(r.x + (150 + (i % 3) * 8) * ps, r.y + (200 - i * 19) * ps,
                   (150 - i * 8) * ps, 17 * ps, i & 1 ? P_PEACH : P_BUTTER);
        c_rect(r.x + (140) * ps, r.y + (58) * ps, 120 * ps, 17 * ps, P_ROSE);
        text_px("TOWER STACK", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 12) {
        DrawRectangleRec(r, P_SKY);
        for (int i = 0; i < 7; i++) {
            float x = r.x + (60 + i * 130) * ps, y = r.y + (200 - i * 24) * ps;
            c_rect(x, y, 82 * ps, 10 * ps, i & 1 ? P_MINT : P_PEACH);
            c_rect(x, y, 82 * ps, 3 * ps, P_CREAM);
        }
        c_rect(r.x + 180 * ps, r.y + 120 * ps, 18 * ps, 22 * ps, P_SAGE);
        c_text_center(TextFormat("%d", (int)(t * 10)), 240, 30, 20, P_PLUM);
        text_px("BOUNCE UP", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 13) {
        DrawRectangleRec(r, P_MINT);
        float cell = 42 * ps;
        float ox = r.x + (r.width - 8 * cell) * 0.5f, oy = r.y + 40 * ps;
        for (int y = 0; y < 5; y++) for (int x = 0; x < 8; x++) {
            c_rect(ox + x * cell, oy + y * cell, cell - 2, cell - 2,
                   (x == 0 || y == 0 || x == 7) ? P_PLUM2 : ((x + y) & 1 ? P_SAGE : P_MINT));
            if (x > 2 && y > 1 && (x * 3 + y * 5) % 7 == 0) {
                c_circle(ox + x * cell + cell * 0.5f, oy + y * cell + cell * 0.5f, 10 * ps, P_SAGE);
                c_circle(ox + x * cell + cell * 0.5f, oy + y * cell + 9 * ps, 6 * ps, P_MINT);
            }
        }
        c_circle(ox + 3 * cell, oy + 3 * cell, 10 * ps, P_SAGE);
        c_circle(ox + 2 * cell, oy + 2 * cell, 8 * ps, P_PLUM);
        c_rect(ox + 2 * cell + 4 * ps, oy + 2 * cell - 8 * ps, 2 * ps, 7 * ps, P_BUTTER);
        text_px("BOOM GARDEN", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 14) {
        DrawRectangleRec(r, P_PLUM);
        float lw = r.width / 4.0f;
        for (int i = 0; i < 4; i++) {
            c_rect(r.x + i * lw, r.y + 28 * ps, lw - 2 * ps, r.height - 34 * ps,
                   (Color){ 76, 59, 84, 255 });
            c_rect(r.x + i * lw, r.y + r.height - 42 * ps, lw - 2 * ps, 3 * ps,
                   i & 1 ? P_MINT : P_PEACH);
            if (i != 2) c_rect(r.x + i * lw + 12 * ps, r.y + (70 + i * 22) * ps,
                               lw - 24 * ps, 8 * ps, i & 1 ? P_MINT : P_PEACH);
        }
        text_px("RHYTHM TAP", r.x + 12 * ps, r.y + 10 * ps, 2, P_CREAM);
    } else if (k == 15) {
        DrawRectangleRec(r, P_PLUM);
        float cell = 24 * ps;
        float ox = r.x + (r.width - 14 * cell) * 0.5f, oy = r.y + 36 * ps;
        for (int y = 0; y < 7; y++) for (int x = 0; x < 14; x++)
            c_rect(ox + x * cell, oy + y * cell, cell - 2, cell - 2,
                   (x + y) % 3 == 0 ? P_CREAM2 : P_PLUM2);
        c_circle(ox + 3 * cell, oy + 2 * cell, 7 * ps, P_SAGE);
        c_circle(ox + 10 * cell, oy + 4 * cell, 7 * ps, P_ROSE);
        text_px("DUNGEON BYTE", r.x + 12 * ps, r.y + 10 * ps, 2, P_CREAM);
    } else if (k == 16) {
        DrawRectangleRec(r, P_CREAM2);
        c_rect(r.x, r.y, r.width, 80 * ps, P_LAVENDER);
        for (int i = 0; i < 3; i++) {
            float x = r.x + (110 + i * 130) * ps;
            c_circle(x, r.y + 80 * ps, 16 * ps, P_PEACH);
            c_circle(x, r.y + 74 * ps, 10 * ps, P_CREAM);
            c_rect(x - 30 * ps, r.y + 30 * ps, 60 * ps, 26 * ps, P_CREAM);
            c_rect(x - 26 * ps, r.y + 36 * ps, 10 * ps, 14 * ps, i & 1 ? P_MINT : P_PLUM2);
            c_rect(x - 10 * ps, r.y + 36 * ps, 10 * ps, 14 * ps, P_BUTTER);
        }
        text_px("CLOUD CAFE", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 17) {
        DrawRectangleRec(r, P_MINT);
        float cw = 62 * ps, ch = 44 * ps;
        float ox = r.x + (r.width - 6 * cw) * 0.5f, oy = r.y + 45 * ps;
        for (int y = 0; y < 4; y++) for (int x = 0; x < 6; x++) {
            c_rect(ox + x * cw, oy + y * ch, cw - 2, ch - 2, P_PEACH);
            c_rect(ox + x * cw + 3, oy + y * ch + 3, cw - 8, ch - 8, P_SAGE);
            if ((x * 5 + y * 3) % 4 == 0) {
                c_circle(ox + x * cw + cw * 0.5f, oy + y * ch + 14 * ps, 9 * ps, P_ROSE);
                c_circle(ox + x * cw + cw * 0.5f, oy + y * ch + 14 * ps, 3 * ps, P_BUTTER);
            }
        }
        text_px("PIXEL GARDEN", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 18) {
        DrawRectangleRec(r, P_PLUM);
        for (int y = 0; y < 5; y++) for (int x = 0; x < 10; x++)
            c_rect(r.x + (x * 48) * ps - fmodf(t * 30 * ps, 48 * ps), r.y + (y * 30 + 50) * ps,
                   46 * ps, 28 * ps, (x + y) & 1 ? (Color){ 76, 59, 84, 255 } : (Color){ 86, 68, 94, 255 });
        c_rect(r.x, r.y + 200 * ps, r.width, 40 * ps, P_LAVENDER);
        c_rect(r.x + 100 * ps, r.y + 172 * ps, 18 * ps, 28 * ps, P_SAGE);
        c_circle(r.x + 260 * ps, r.y + 188 * ps, 12 * ps, P_ROSE);
        c_line(r.x + 118 * ps, r.y + 180 * ps, r.x + 150 * ps, r.y + 160 * ps, P_BUTTER);
        text_px("ONE BUTTON DUNGEON", r.x + 12 * ps, r.y + 10 * ps, 2, P_CREAM);
    } else if (k == 19) {
        DrawRectangleRec(r, P_LAVENDER);
        c_rect(r.x + 30 * ps, r.y + 20 * ps, 230 * ps, 230 * ps, P_CREAM);
        for (int f = 0; f < 6; f++)
            c_rect(r.x + 34 * ps, r.y + (42 + f * 32) * ps, 222 * ps, 2 * ps, P_PEACH);
        c_rect(r.x + 52 * ps, r.y + (108) * ps, 70 * ps, 28 * ps, P_BUTTER);
        c_circle(r.x + 72 * ps, r.y + 122 * ps, 6 * ps, P_ROSE);
        c_circle(r.x + 96 * ps, r.y + 122 * ps, 6 * ps, P_MINT);
        text_px("ENDLESS LIFT", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 20) {
        DrawRectangleRec(r, P_LAVENDER);
        float cell = 42 * ps, ox = r.x + (r.width - 3 * cell) * 0.5f, oy = r.y + 38 * ps;
        c_rect(ox - 5, oy - 5, 3 * cell + 10, 3 * cell + 10, P_CREAM);
        for (int y = 0; y < 3; y++) for (int x = 0; x < 3; x++) {
            c_rect(ox + x * cell, oy + y * cell, cell, cell, P_CREAM2);
            c_rect_lines(ox + x * cell, oy + y * cell, cell, cell, 1, P_PLUM2);
            if ((x + y) % 2 == 0) c_line(ox + x * cell + 10 * ps, oy + y * cell + 10 * ps,
                                         ox + x * cell + cell - 10 * ps, oy + y * cell + cell - 10 * ps, P_ROSE);
            else c_circle(ox + x * cell + cell * 0.5f, oy + y * cell + cell * 0.5f, 10 * ps, P_SKY);
        }
        text_px("TIC TAC TOE", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 21) {
        DrawRectangleRec(r, P_LAVENDER);
        float cw = 48 * ps, ch = 62 * ps, ox = r.x + (r.width - 4 * cw) * 0.5f, oy = r.y + 38 * ps;
        for (int y = 0; y < 3; y++) for (int x = 0; x < 4; x++) {
            if ((x + y) % 3 == 0) {
                c_rect(ox + x * cw + 2 * ps, oy + y * ch + 2 * ps, cw - 4 * ps, ch - 4 * ps, P_CREAM);
                c_text_center_scale(TextFormat("%d", (x + y) % 8 + 1), ox + x * cw + cw * 0.5f,
                                    oy + y * ch + 12 * ps, 2, P_ROSE);
            } else {
                c_rect(ox + x * cw + 2 * ps, oy + y * ch + 2 * ps, cw - 4 * ps, ch - 4 * ps, P_PLUM);
                c_rect_lines(ox + x * cw + 4 * ps, oy + y * ch + 4 * ps, cw - 8 * ps, ch - 8 * ps, 1 * ps, P_LAVENDER);
            }
        }
        text_px("MEMORY MATCH", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 22) {
        DrawRectangleRec(r, P_LAVENDER);
        float cell = 38 * ps, ox = r.x + (r.width - 5 * cell) * 0.5f, oy = r.y + 45 * ps;
        for (int y = 0; y < 6; y++) for (int x = 0; x < 6; x++)
            c_circle(ox + x * cell, oy + y * cell, 3 * ps, P_PLUM);
        for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) if ((x + y) % 4 == 0) {
            c_rect(ox + x * cell + 4 * ps, oy + y * cell + 4 * ps, cell - 8 * ps, cell - 8 * ps,
                   (x + y) % 8 == 0 ? P_ROSE : P_SKY);
        }
        c_line(ox, oy, ox + cell, oy, P_PLUM2);
        c_line(ox, oy, ox, oy + cell, P_PLUM2);
        text_px("DOTS & BOXES", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 23) {
        DrawRectangleRec(r, P_CREAM2);
        float cell = 24 * ps, ox = r.x + (r.width - 10 * cell) * 0.5f, oy = r.y + 38 * ps;
        for (int y = 0; y < 10; y++) for (int x = 0; x < 10; x++)
            c_rect(ox + x * cell, oy + y * cell, cell - 1, cell - 1, (x + y) & 1 ? P_MINT : P_SKY);
        c_line(ox + 2 * cell, oy + 8 * cell, ox + 8 * cell, oy + 2 * cell, P_PEACH);
        c_line(ox + 3 * cell, oy + 8 * cell, ox + 9 * cell, oy + 2 * cell, P_PEACH);
        c_line(ox + 8 * cell, oy + 7 * cell, ox + 2 * cell, oy + 3 * cell, P_ROSE);
        text_px("SNAKES & LADDERS", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 24) {
        DrawRectangleRec(r, P_CREAM2);
        c_rect(r.x + 100 * ps, r.y + 55 * ps, 360 * ps, 160 * ps, P_PEACH);
        for (int x = 0; x < 6; x++) {
            c_circle(r.x + (135 + x * 56) * ps, r.y + 100 * ps, 20 * ps, P_SAGE);
            c_circle(r.x + (135 + x * 56) * ps, r.y + 170 * ps, 20 * ps, P_SAGE);
        }
        c_circle(r.x + 95 * ps, r.y + 135 * ps, 25 * ps, P_SAGE);
        c_circle(r.x + 465 * ps, r.y + 135 * ps, 25 * ps, P_SAGE);
        c_circle(r.x + 135 * ps, r.y + 96 * ps, 3 * ps, P_ROSE);
        c_circle(r.x + 191 * ps, r.y + 100 * ps, 3 * ps, P_SKY);
        text_px("MANCALA", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 25) {
        DrawRectangleRec(r, P_SAGE);
        for (int i = 0; i < 4; i++) {
            float x = r.x + (130 + i * 65) * ps, y = r.y + 80 * ps;
            c_rect(x, y, 44 * ps, 62 * ps, P_CREAM);
            c_rect_lines(x, y, 44 * ps, 62 * ps, 1 * ps, P_PLUM);
            c_text_center_scale(TextFormat("%c", 'A' + i), x + 22 * ps, y + 12 * ps, 2, P_ROSE);
        }
        c_circle(r.x + 380 * ps, r.y + 180 * ps, 12 * ps, P_SKY);
        DrawTriangle((Vector2){ r.x + 368 * ps, r.y + 180 * ps }, (Vector2){ r.x + 356 * ps, r.y + 172 * ps },
                     (Vector2){ r.x + 356 * ps, r.y + 188 * ps }, P_SKY);
        text_px("GO FISH", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 26) {
        DrawRectangleRec(r, P_LAVENDER);
        for (int i = 0; i < 4; i++) {
            float x = r.x + (170 + i * 45) * ps;
            c_rect(x, r.y + 80 * ps, 34 * ps, 52 * ps, P_CREAM);
            c_rect_lines(x, r.y + 80 * ps, 34 * ps, 52 * ps, 1 * ps, P_PLUM);
            if (i == 2) c_text_center_scale("Q", x + 17 * ps, r.y + 94 * ps, 2, P_ROSE);
        }
        text_px("OLD MAID", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 27) {
        DrawRectangleRec(r, P_LAVENDER);
        for (int i = 0; i < 5; i++) c_rect(r.x + (140 + i * 46) * ps, r.y + 100 * ps,
                                           40 * ps, 24 * ps, P_CREAM);
        c_text_center_scale("6", r.x + 158 * ps, r.y + 106 * ps, 1, P_PLUM);
        c_text_center_scale("6", r.x + 180 * ps, r.y + 106 * ps, 1, P_PLUM);
        text_px("DOMINOES", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 28) {
        DrawRectangleRec(r, P_LAVENDER);
        for (int j = 0; j < 3; j++) {
            float o = j * 8 * ps, sz = (150 - j * 18) * ps;
            float bx = r.x + r.width * 0.5f - sz * 0.5f, by = r.y + 40 * ps + o;
            c_rect_lines(bx, by, sz, sz, 2 * ps, P_PLUM);
        }
        c_circle(r.x + r.width * 0.5f - 30 * ps, r.y + 90 * ps, 6 * ps, P_ROSE);
        c_circle(r.x + r.width * 0.5f + 30 * ps, r.y + 150 * ps, 6 * ps, P_SKY);
        text_px("NINE MEN'S MORRIS", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (k == 29) {
        DrawRectangleRec(r, (Color){ 22, 16, 22, 255 });
        for (int i = 0; i < 4; i++) {
            float inset = (20 + i * 28) * ps;
            c_rect(r.x + inset, r.y + (50 - i * 8) * ps, (r.width - inset * 2), (150 + i * 16) * ps,
                   (Color){ 54, 42, 44, 255 });
            c_rect_lines(r.x + inset, r.y + (50 - i * 8) * ps, (r.width - inset * 2),
                         (150 + i * 16) * ps, 1 * ps, P_PLUM2);
        }
        c_rect(r.x + 220 * ps, r.y + 92 * ps, 18 * ps, 18 * ps, P_ROSE);
        c_rect(r.x + 224 * ps, r.y + 96 * ps, 4 * ps, 4 * ps, P_CREAM);
        c_rect(r.x + 194 * ps, r.y + 130 * ps, 70 * ps, 80 * ps, P_PLUM);
        c_rect(r.x + 206 * ps, r.y + 118 * ps, 46 * ps, 22 * ps, P_PLUM2);
        c_rect(r.x + 214 * ps, r.y + 108 * ps, 30 * ps, 14 * ps, P_CREAM2);
        c_rect(r.x + 180 * ps, r.y + 176 * ps, 18 * ps, 34 * ps, P_PEACH);
        c_rect(r.x + 260 * ps, r.y + 176 * ps, 18 * ps, 34 * ps, P_PEACH);
        c_rect(r.x + 12 * ps, r.y + 10 * ps, 170 * ps, 122 * ps, (Color){ 18, 14, 20, 150 });
        text_px("HELL BYTE", r.x + 20 * ps, r.y + 18 * ps, 2, P_BUTTER);
        text_px("RAYCAST FPS", r.x + 20 * ps, r.y + 40 * ps, 1, P_ROSE);
    } else if (k == 30) {
        DrawRectangleGradientV(r.x, r.y, r.width, r.height,
                               (Color){ 92, 74, 104, 255 }, (Color){ 238, 170, 146, 255 });
        float hx = r.x + r.width * 0.5f, gy = r.y + r.height * 0.55f;
        DrawTriangle((Vector2){ r.x, r.y + r.height }, (Vector2){ r.x + r.width, r.y + r.height },
                     (Vector2){ hx, gy }, (Color){ 38, 36, 42, 255 });
        DrawTriangle((Vector2){ r.x + r.width * 0.45f, r.y + r.height },
                     (Vector2){ r.x + r.width * 0.55f, r.y + r.height },
                     (Vector2){ hx, gy }, (Color){ 58, 54, 62, 255 });
        for (int i = 0; i < 5; i++) {
            float left = r.x + (8 + i * 18) * ps, right = hx - (8 + i * 10) * ps;
            float top = r.y + (50 + i * 6) * ps, bottom = r.y + (r.height - 10) * ps;
            c_rect(left, top, right - left, bottom - top, i & 1 ? P_PEACH : P_LAVENDER);
            for (int w = 0; w < 3; w++)
                c_rect(left + (8 + w * 18) * ps, top + (12 + w * 14) * ps, 8 * ps, 5 * ps,
                       (Color){ 236, 216, 146, 255 });
        }
        for (int i = 0; i < 5; i++) {
            float left = hx + (8 + i * 10) * ps, right = r.x + r.width - (8 + i * 18) * ps;
            float top = r.y + (50 + i * 6) * ps, bottom = r.y + (r.height - 10) * ps;
            c_rect(left, top, right - left, bottom - top, i & 1 ? P_LAVENDER : P_PEACH);
            for (int w = 0; w < 3; w++)
                c_rect(left + (8 + w * 16) * ps, top + (12 + w * 14) * ps, 8 * ps, 5 * ps,
                       (Color){ 236, 216, 146, 255 });
        }
        c_rect(r.x + 236 * ps, r.y + 116 * ps, 8 * ps, 26 * ps, (Color){ 226, 198, 96, 255 });
        c_rect(r.x + 214 * ps, r.y + 150 * ps, 52 * ps, 18 * ps, P_ROSE);
        c_rect(r.x + 224 * ps, r.y + 142 * ps, 32 * ps, 12 * ps, P_PLUM);
        c_rect(r.x + 218 * ps, r.y + 146 * ps, 8 * ps, 4 * ps, P_BUTTER);
        c_rect(r.x + 254 * ps, r.y + 146 * ps, 8 * ps, 4 * ps, P_BUTTER);
        c_rect(r.x + 388 * ps, r.y + 8 * ps, 64 * ps, 64 * ps, (Color){ 15, 12, 18, 190 });
        c_rect_lines(r.x + 388 * ps, r.y + 8 * ps, 64 * ps, 64 * ps, 1 * ps, P_BUTTER);
        text_px("BYTE CITY 3D", r.x + 20 * ps, r.y + 18 * ps, 2, P_BUTTER);
        text_px("3D CITY", r.x + 20 * ps, r.y + 40 * ps, 1, P_ROSE);
    } else {
        c_rect(r.x + 12 * ps, r.y + 12 * ps, r.width - 24 * ps, r.height - 24 * ps, P_CREAM2);
    }
}

static void preview_lum(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    DrawRectangleGradientV(r.x, r.y, r.width, r.height, (Color){ 24, 18, 28, 255 },
                           (Color){ 46, 34, 48, 255 });
    for (int i = 0; i < 4; i++) {
        float x = r.x + (44 + i * 105) * ps;
        float y = r.y + (170 + (i % 2) * 35) * ps;
        c_rect(x, y, 80 * ps, 12 * ps, P_PLUM2);
        c_rect(x, y, 80 * ps, 3 * ps, P_PEACH);
    }
    float cx = r.x + r.width * 0.52f;
    float cy = r.y + 140 * ps;
    c_circle(cx + 20 * ps, cy - 60 * ps, 38 * ps, (Color){ 255, 222, 150, 48 });
    c_rect(cx - 7 * ps, cy - 8 * ps, 14 * ps, 22 * ps, P_CREAM);
    c_rect(cx - 7 * ps, cy + 8 * ps, 14 * ps, 6 * ps, P_PEACH);
    c_circle(cx, cy - 16 * ps, 7 * ps, P_BUTTER);
    c_circle(cx, cy - 19 * ps, 3 * ps, P_CREAM);
    c_circle(r.x + 90 * ps, r.y + 120 * ps, 5 * ps, P_BUTTER);
    text_px("LUM", r.x + 12 * ps, r.y + 10 * ps, 2, P_CREAM);
    text_px("THE LAST CANDLE", r.x + 12 * ps, r.y + 30 * ps, 1, P_BUTTER);
}

static void preview_borrow(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    c_rect(r.x, r.y, r.width, r.height, (Color){ 78, 60, 70, 255 });
    c_rect(r.x, r.y + 120 * ps, r.width, 150 * ps, (Color){ 90, 68, 60, 255 });
    for (int x = 0; x < r.width; x += 30 * ps) c_rect(r.x + x, r.y, 2 * ps, 120 * ps,
                                                    (Color){ 104, 82, 94, 255 });
    c_circle(r.x + 150 * ps, r.y + 120 * ps, 20 * ps, (Color){ 226, 222, 240, 190 });
    c_rect(r.x + 144 * ps, r.y + 120 * ps, 12 * ps, 24 * ps, (Color){ 226, 222, 240, 140 });
    c_circle(r.x + 145 * ps, r.y + 116 * ps, 2 * ps, P_PLUM);
    c_circle(r.x + 155 * ps, r.y + 116 * ps, 2 * ps, P_PLUM);
    c_rect(r.x + 290 * ps, r.y + 150 * ps, 54 * ps, 10 * ps, P_SAGE);
    c_rect(r.x + 286 * ps, r.y + 160 * ps, 4 * ps, 30 * ps, P_SAGE);
    c_rect(r.x + 344 * ps, r.y + 160 * ps, 4 * ps, 30 * ps, P_SAGE);
    c_rect(r.x + 300 * ps, r.y + 144 * ps, 34 * ps, 4 * ps, P_SAGE);
    c_text_center_scale("LAMP", r.x + 90 * ps, r.y + 54 * ps, 1, P_BUTTER);
    c_text_center_scale("CHAIR", r.x + 316 * ps, r.y + 132 * ps, 1, P_SAGE);
    text_px("MX. BORROW", r.x + 12 * ps, r.y + 10 * ps, 2, P_LAVENDER);
}

static void preview_mugshot(Rectangle r, float t, float s) {
    (void)s;
    float ps = r.height / 270.0f;
    c_rect(r.x, r.y, r.width, r.height, P_PLUM);
    for (int x = 0; x < r.width; x += 26 * ps) c_rect(r.x + x, r.y, 8 * ps, r.height,
                                                      (Color){ 72, 54, 74, 255 });
    c_rect(r.x + 26 * ps, r.y + 50 * ps, 120 * ps, 150 * ps, P_CREAM);
    c_rect_lines(r.x + 26 * ps, r.y + 50 * ps, 120 * ps, 150 * ps, 2 * ps, P_PLUM);
    c_text_center_scale("TARGET", r.x + 86 * ps, r.y + 62 * ps, 1, P_PLUM);
    c_circle(r.x + 86 * ps, r.y + 130 * ps, 34 * ps, P_CREAM);
    c_rect(r.x + 62 * ps, r.y + 108 * ps, 48 * ps, 14 * ps, P_PLUM2);
    c_circle(r.x + 73 * ps, r.y + 133 * ps, 4 * ps, P_PLUM);
    c_circle(r.x + 99 * ps, r.y + 133 * ps, 4 * ps, P_PLUM);
    c_rect(r.x + 76 * ps, r.y + 150 * ps, 20 * ps, 4 * ps, P_ROSE);
    c_circle(r.x + 280 * ps, r.y + 128 * ps, 58 * ps, P_CREAM);
    c_rect(r.x + 230 * ps, r.y + 92 * ps, 100 * ps, 24 * ps, P_PLUM2);
    c_circle(r.x + 257 * ps, r.y + 130 * ps, 6 * ps, P_PLUM);
    c_circle(r.x + 303 * ps, r.y + 130 * ps, 6 * ps, P_PLUM);
    c_rect(r.x + 266 * ps, r.y + 156 * ps, 28 * ps, 5 * ps, P_ROSE);
    c_rect(r.x + 360 * ps, r.y + 208 * ps, 46 * ps, 26 * ps, P_PLUM2);
    c_circle(r.x + 383 * ps, r.y + 218 * ps, 10 * ps, P_SKY);
    text_px("MUGSHOT", r.x + 12 * ps, r.y + 10 * ps, 2, P_PEACH);
}

static void preview_3d(Rectangle r, float t, float s, int id) {
    (void)s;
    float ps = r.height / 270.0f;
    if (id == 55) {
        c_rect(r.x, r.y, r.width, r.height, (Color){ 20, 16, 26, 255 });
        for (int i = 0; i < 5; i++) c_rect(r.x + (30 + i * 95) * ps, r.y + (170 + (i % 2) * 30) * ps,
                                          70 * ps, 8 * ps, P_PLUM2);
        c_circle(r.x + r.width * 0.5f, r.y + 132 * ps, 44 * ps, (Color){ 255, 238, 170, 18 });
        c_circle(r.x + r.width * 0.5f, r.y + 132 * ps, 13 * ps, P_ROSE);
        c_circle(r.x + r.width * 0.5f, r.y + 132 * ps, 7 * ps, (Color){ 20, 16, 26, 255 });
        c_circle(r.x + r.width * 0.5f, r.y + 132 * ps, 3 * ps, P_BUTTER);
        c_rect(r.x + r.width * 0.5f - 1, r.y + 94 * ps, 2, 18 * ps, P_CREAM);
        c_rect(r.x + r.width * 0.5f - 1, r.y + 152 * ps, 2, 18 * ps, P_CREAM);
        text_px("NULL SECTOR", r.x + 12 * ps, r.y + 10 * ps, 2, P_BUTTER);
    } else if (id == 56) {
        c_rect(r.x, r.y, r.width, r.height, (Color){ 18, 14, 34, 255 });
        float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.5f;
        for (int i = 0; i < 7; i++) {
            float w = (40 + i * 36) * ps, h = (26 + i * 24) * ps;
            c_rect_lines(cx - w, cy - h, w * 2, h * 2, 2 * ps,
                         i & 1 ? P_SKY : P_ROSE);
        }
        c_circle(cx, cy, 4 * ps, P_BUTTER);
        text_px("GRAVITY RUN", r.x + 12 * ps, r.y + 10 * ps, 2, P_SKY);
    } else if (id == 57) {
        c_rect(r.x, r.y, r.width, r.height, P_SAGE);
        float cx = r.x + r.width * 0.5f, cy = r.y + 120 * ps;
        c_rect(cx - 4 * ps, cy, 8 * ps, 100 * ps, P_PLUM2);
        for (int i = 0; i < 5; i++) {
            float a = i * 1.256f;
            c_circle(cx + cosf(a) * 48 * ps, cy + sinf(a) * 48 * ps, 22 * ps,
                     i & 1 ? P_ROSE : P_BUTTER);
        }
        c_circle(cx, cy, 24 * ps, P_PEACH);
        c_circle(cx, cy, 10 * ps, P_PLUM);
        c_rect(r.x + 300 * ps, r.y + 180 * ps, 28 * ps, 34 * ps, P_MINT);
        c_circle(r.x + 314 * ps, r.y + 172 * ps, 10 * ps, P_CREAM);
        text_px("IRON BLOOM", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (id == 58) {
        c_rect(r.x, r.y, r.width, r.height, (Color){ 8, 26, 32, 255 });
        for (int i = 0; i < 6; i++) c_rect(r.x + (30 + i * 80) * ps, r.y + 30 * ps,
                                           3 * ps, 190 * ps, P_PLUM2);
        c_circle(r.x + r.width * 0.5f, r.y + 150 * ps, 30 * ps, P_BUTTER);
        c_circle(r.x + r.width * 0.5f, r.y + 150 * ps, 18 * ps, P_CREAM);
        for (int i = 0; i < 5; i++) c_circle(r.x + (100 + i * 70) * ps,
                                             r.y + (80 + (i * 37) % 90) * ps, 3 * ps, P_SKY);
        c_rect(r.x + 20 * ps, r.y + 20 * ps, 90 * ps, 12 * ps, (Color){ 8, 26, 32, 200 });
        text_px("DEEP SIX", r.x + 12 * ps, r.y + 10 * ps, 2, P_SKY);
    } else {
        c_rect(r.x, r.y, r.width, r.height, (Color){ 18, 20, 42, 255 });
        c_circle(r.x + r.width - 48 * ps, r.y + 38 * ps, 18 * ps, P_BUTTER);
        for (int i = 0; i < 5; i++) {
            float x = r.x + (30 + i * 90) * ps;
            float h = (60 + (i * 31) % 90) * ps;
            c_rect(x, r.y + 230 * ps - h, 70 * ps, h, i & 1 ? P_PLUM2 : P_SKY);
            for (int w = 0; w < 2; w++) c_rect(x + 10 * ps, r.y + 230 * ps - h + 12 * ps + w * 14 * ps,
                                               6 * ps, 4 * ps, P_BUTTER);
        }
        c_rect(r.x + 220 * ps, r.y + 186 * ps, 22 * ps, 34 * ps, P_MINT);
        c_circle(r.x + 231 * ps, r.y + 180 * ps, 8 * ps, P_CREAM);
        text_px("SKYLINE HEIST", r.x + 12 * ps, r.y + 10 * ps, 2, P_BUTTER);
    }
}

static void preview_wave9(Rectangle r, float t, float s, int fam) {
    (void)s;
    float ps = r.height / 270.0f;
    if (fam == 0) {
        c_rect(r.x, r.y, r.width, r.height, (Color){ 22, 18, 28, 255 });
        for (int i = 0; i < 4; i++) c_rect(r.x + (40 + i * 110) * ps, r.y + 190 * ps, 80 * ps, 8 * ps, P_PLUM2);
        c_circle(r.x + r.width * 0.5f, r.y + 130 * ps, 40 * ps, (Color){ 255, 230, 170, 20 });
        c_circle(r.x + r.width * 0.5f, r.y + 130 * ps, 14 * ps, P_ROSE);
        c_circle(r.x + r.width * 0.5f, r.y + 130 * ps, 7 * ps, (Color){ 22, 18, 28, 255 });
        c_circle(r.x + r.width * 0.5f, r.y + 130 * ps, 3 * ps, P_BUTTER);
        text_px("COMBAT 3D", r.x + 12 * ps, r.y + 10 * ps, 2, P_BUTTER);
    } else if (fam == 1) {
        c_rect(r.x, r.y, r.width, r.height, P_SAGE);
        c_rect(r.x, r.y + 160 * ps, r.width, 110 * ps, P_PLUM2);
        c_circle(r.x + 300 * ps, r.y + 100 * ps, 28 * ps, P_ROSE);
        c_circle(r.x + 300 * ps, r.y + 100 * ps, 12 * ps, P_CREAM);
        c_rect(r.x + 140 * ps, r.y + 150 * ps, 28 * ps, 40 * ps, P_MINT);
        c_circle(r.x + 154 * ps, r.y + 142 * ps, 11 * ps, P_CREAM);
        c_rect(r.x + 176 * ps, r.y + 160 * ps, 48 * ps, 4 * ps, P_BUTTER);
        text_px("HERO 3D", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (fam == 2) {
        c_rect(r.x, r.y, r.width, r.height, P_CREAM2);
        c_rect(r.x + 30 * ps, r.y + 40 * ps, 200 * ps, 180 * ps, P_CREAM);
        c_rect(r.x + 250 * ps, r.y + 40 * ps, 200 * ps, 180 * ps, P_LAVENDER);
        c_line(r.x + 230 * ps, r.y + 130 * ps, r.x + 250 * ps, r.y + 130 * ps, P_BUTTER);
        c_circle(r.x + 120 * ps, r.y + 130 * ps, 18 * ps, P_MINT);
        c_circle(r.x + 360 * ps, r.y + 130 * ps, 18 * ps, P_ROSE);
        c_rect(r.x + 112 * ps, r.y + 120 * ps, 16 * ps, 20 * ps, P_SKY);
        text_px("PUZZLE 3D", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (fam == 3) {
        c_rect(r.x, r.y, r.width, r.height, (Color){ 18, 14, 34, 255 });
        float cx = r.x + r.width * 0.5f, cy = r.y + 135 * ps;
        for (int i = 0; i < 6; i++) {
            float w = (40 + i * 38) * ps, h = (24 + i * 24) * ps;
            c_rect_lines(cx - w, cy - h, w * 2, h * 2, 2 * ps, i & 1 ? P_SKY : P_ROSE);
        }
        c_rect(cx - 16 * ps, cy - 8 * ps, 32 * ps, 16 * ps, P_BUTTER);
        text_px("VEHICLE 3D", r.x + 12 * ps, r.y + 10 * ps, 2, P_SKY);
    } else if (fam == 4) {
        c_rect(r.x, r.y, r.width, r.height, (Color){ 26, 22, 34, 255 });
        c_circle(r.x + r.width * 0.5f, r.y + 135 * ps, 50 * ps, (Color){ 255, 230, 170, 16 });
        DrawTriangle((Vector2){ r.x + 120 * ps, r.y + 90 * ps }, (Vector2){ r.x + 200 * ps, r.y + 60 * ps },
                     (Vector2){ r.x + 200 * ps, r.y + 120 * ps }, (Color){ 244, 140, 150, 35 });
        c_circle(r.x + 190 * ps, r.y + 90 * ps, 8 * ps, P_ROSE);
        text_px("STEALTH 3D", r.x + 12 * ps, r.y + 10 * ps, 2, P_CREAM);
    } else if (fam == 5) {
        c_rect(r.x, r.y, r.width, r.height, P_MINT);
        c_rect(r.x + 30 * ps, r.y + 50 * ps, r.width - 60 * ps, 150 * ps, P_SAGE);
        c_line(r.x + r.width * 0.5f, r.y + 50 * ps, r.x + r.width * 0.5f, r.y + 200 * ps, P_CREAM);
        c_circle(r.x + r.width * 0.5f, r.y + 135 * ps, 20 * ps, P_CREAM);
        c_circle(r.x + r.width * 0.5f, r.y + 135 * ps, 10 * ps, P_ROSE);
        text_px("SPORT 3D", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else if (fam == 6) {
        c_rect(r.x, r.y, r.width, r.height, P_LAVENDER);
        c_rect(r.x + 210 * ps, r.y + 60 * ps, 22 * ps, 150 * ps, P_PLUM2);
        c_rect(r.x + 190 * ps, r.y + 52 * ps, 62 * ps, 10 * ps, P_CREAM);
        for (int i = 0; i < 4; i++) c_circle(r.x + (130 + i * 55) * ps, r.y + 210 * ps, 8 * ps,
                                              i & 1 ? P_ROSE : P_BUTTER);
        text_px("TOWER 3D", r.x + 12 * ps, r.y + 10 * ps, 2, P_PLUM);
    } else {
        c_rect(r.x, r.y, r.width, r.height, P_PLUM);
        c_circle(r.x + r.width - 70 * ps, r.y + 50 * ps, 30 * ps, P_BUTTER);
        c_circle(r.x + r.width - 60 * ps, r.y + 42 * ps, 22 * ps, P_PLUM);
        c_circle(r.x + 100 * ps, r.y + 90 * ps, 3 * ps, P_CREAM);
        c_circle(r.x + 150 * ps, r.y + 60 * ps, 2 * ps, P_CREAM);
        c_rect(r.x + 40 * ps, r.y + 180 * ps, 40 * ps, 40 * ps, P_LAVENDER);
        c_rect(r.x + 100 * ps, r.y + 160 * ps, 50 * ps, 60 * ps, P_MINT);
        text_px("DREAM 3D", r.x + 12 * ps, r.y + 10 * ps, 2, P_CREAM);
    }
}

static void draw_menu_preview(const MenuLayout *l, float t) {
    float s = l->s;
    int u = l->u;
    Rectangle f = l->frame;
    Rectangle scr = l->screen;

    DrawRectangle((int)(f.x + 8 * s), (int)(f.y + 10 * s), (int)f.width, (int)f.height,
                  (Color){ 61, 47, 66, 48 });
    DrawRectangleRec(f, P_CREAM);
    DrawRectangleLinesEx(f, 3.0f * s, P_PLUM);
    DrawRectangleLinesEx((Rectangle){ f.x + 8 * s, f.y + 8 * s, f.width - 16 * s,
                                      f.height - 16 * s }, 2.0f * s, P_PEACH);
    DrawRectangleRec(scr, P_PLUM);

    BeginScissorMode((int)scr.x, (int)scr.y, (int)scr.width, (int)scr.height);
    if (selected == 0) preview_paddle(scr, t, s);
    if (selected == 1) preview_snake(scr, t, s);
    if (selected == 2) preview_brick(scr, t, s);
    if (selected == 3) preview_block(scr, t, s);
    if (selected == 4) preview_rock(scr, t, s);
    if (selected == 5) preview_invaders(scr, t, s);
    if (selected == 6) preview_merge(scr, t, s);
    if (selected == 7) preview_mine(scr, t, s);
    if (selected == 8) preview_blackjack(scr, t, s);
    if (selected == 9) preview_hopper(scr, t, s);
    if (selected == 10) preview_gem(scr, t, s);
    if (selected == 11) preview_lights(scr, t, s);
    if (selected == 12) preview_simon(scr, t, s);
    if (selected == 13) preview_sokoban(scr, t, s);
    if (selected == 14) preview_jump(scr, t, s);
    if (selected == 15) preview_star(scr, t, s);
    if (selected == 16) preview_dig(scr, t, s);
    if (selected == 17) preview_racer(scr, t, s);
    if (selected == 18) preview_sudoku(scr, t, s);
    if (selected == 19) preview_tower(scr, t, s);
    if (selected == 20) {
        if (sky_preview_ok) {
            DrawTexturePro(sky_preview.texture,
                           (Rectangle){ 0, 0, 960, -540 },
                           scr, (Vector2){ 0, 0 }, 0, WHITE);
        } else {
            DrawRectangleRec(scr, P_SKY);
        }
    }
    if (selected >= 55 && selected <= 59) preview_3d(scr, t, s, selected);
    if (selected >= 60 && selected <= 99) preview_wave9(scr, t, s, (selected - 60) / 5);

    if (selected == 52) preview_lum(scr, t, s);
    if (selected == 53) preview_borrow(scr, t, s);
    if (selected == 54) preview_mugshot(scr, t, s);
    if (selected >= 21 && selected <= 30) preview_new(scr, t, s, selected - 21);
    if (selected >= 31 && selected <= 40) preview_new(scr, t, s, selected - 21);
    if (selected >= 41 && selected <= 51) preview_new(scr, t, s, selected - 21);
    EndScissorMode();

    for (int y = (int)scr.y; y < scr.y + scr.height; y += (int)fmaxf(3.0f, 4.0f * s))
        DrawRectangle((int)scr.x, y, (int)scr.width, 1, (Color){ 0, 0, 0, 24 });

    // Screws and power LED.
    float screw = fmaxf(3.0f, 4.0f * s);
    Color sc = P_PLUM2;
    DrawRectangle((int)(f.x + 8 * s), (int)(f.y + 8 * s), (int)screw, (int)screw, sc);
    DrawRectangle((int)(f.x + f.width - 8 * s - screw), (int)(f.y + 8 * s), (int)screw, (int)screw, sc);
    DrawRectangle((int)(f.x + 8 * s), (int)(f.y + f.height - 8 * s - screw), (int)screw, (int)screw, sc);
    DrawRectangle((int)(f.x + f.width - 8 * s - screw), (int)(f.y + f.height - 8 * s - screw),
                  (int)screw, (int)screw, sc);
    DrawCircleV((Vector2){ f.x + f.width - 18 * s, f.y + f.height - 18 * s }, 3.0f * s, P_MINT);

    // Plaque below the CRT.
    Rectangle plate = { f.x, f.y + f.height + 12.0f * s, f.width, 80.0f * s };
    pixel_panel(plate, P_CREAM, P_PLUM2, 2.0f * s);
    int small = u - 1 > 0 ? u - 1 : 1;
    float sy = plate.y + 5.0f * s;
    float ty = sy + 8.0f * small + 14.0f * s;
    text_px("NOW PLAYING", plate.x + 14.0f * s, sy, small, P_PLUM2);
    text_px(games[selected]->title, plate.x + 14.0f * s, ty, u, P_PLUM);
    text_px_right("ENTER", plate.x + plate.width - 14.0f * s, ty, u,
                  ((int)(t * 2.2f) & 1) ? P_ROSE : P_PLUM);
}

static void draw_menu_footer(const MenuLayout *l) {
    float s = l->s;
    int fs = s >= 2.4f ? 4 : s >= 1.4f ? 3 : s >= 0.95f ? 2 : 1;
    float y1 = l->oy + 720.0f * s - 58.0f * s;
    float y2 = y1 + 10.0f * fs + 8.0f * s;
    char line[96];
    snprintf(line, sizeof(line), "ARROWS / MOUSE  SELECT     ENTER  PLAY     1-0  START     T  2P %s",
             core_two_player() ? "ON" : "OFF");
    text_px(line, l->ox + 56.0f * s, y1, fs, P_PLUM);
    char sound[80];
    snprintf(sound, sizeof(sound), "M SOUND %s %d%%    [ ] VOLUME     F11 FULLSCREEN     ESC QUIT",
             a_muted() ? "MUTE" : "ON", a_volume_percent());
    text_px(sound, l->ox + 56.0f * s, y2, fs, P_PLUM2);
}

static void draw_menu_native(void) {
    MenuLayout l = menu_layout();
    float t = (float)GetTime();
    draw_menu_background(&l, t);
    draw_menu_plaque(&l);
    draw_menu_board(&l, t);
    draw_menu_preview(&l, t);
    draw_menu_footer(&l);
}

// ---------------------------------------------------------------------------
// Game presentation: pastel cabinet bezel, pixel-art top/bottom bars.
// ---------------------------------------------------------------------------

static void draw_pastel_wall(int rw, int rh, float s) {
    DrawRectangle(0, 0, rw, rh, P_CREAM2);
    float tile = 56.0f * s;
    for (int yy = 0; yy < rh; yy += (int)tile) {
        for (int xx = 0; xx < rw; xx += (int)tile) {
            int on = ((xx / (int)tile) + (yy / (int)tile)) & 1;
            DrawRectangle(xx, yy, (int)(tile + 1), (int)(tile + 1),
                          on ? P_CREAM : P_CREAM2);
        }
    }
    float step = fmaxf(4.0f, 8.0f * s);
    for (int i = 0; i < 12; i++) {
        float x = fmodf(i * 173.0f * s + 40.0f * s, (float)rw);
        float y = fmodf(i * 97.0f * s + 20.0f * s, (float)rh);
        DrawRectangle((int)x, (int)y, (int)step, (int)step,
                      (i & 1) ? (Color){ 244, 177, 155, 80 } : (Color){ 190, 174, 221, 70 });
    }
}

static void draw_native_hud(const Game *g, int rw, float s) {
    float h = 46.0f * s;
    int hu = (int)(2.2f * s + 0.5f);
    if (hu < 2) hu = 2;
    DrawRectangle(0, 0, rw, (int)h, P_CREAM);
    DrawRectangle(0, (int)h - (int)(2 * s), rw, (int)(2 * s), P_PLUM);
    DrawRectangle((int)(28 * s), (int)(h * 0.5f - 5 * s), (int)(10 * s), (int)(10 * s), P_PEACH);

    text_px(g->title, 48.0f * s, h * 0.5f - 4.0f * hu, hu, P_PLUM);
    if (g->hud) {
        const char *status = g->hud();
        text_px_right(status, rw - 28.0f * s, h * 0.5f - 4.0f * hu, hu, P_ROSE);
    }
}

static void draw_native_footer(const Game *g, int rw, int rh, float s) {
    float h = 44.0f * s;
    float y = (float)rh - h;
    int hu = (int)(2.2f * s + 0.5f);
    if (hu < 2) hu = 2;
    int hs = hu - 1 > 0 ? hu - 1 : 1;

    DrawRectangle(0, (int)y, rw, (int)h, P_CREAM);
    DrawRectangle(0, (int)y, rw, (int)(2 * s), P_PLUM);

    if (g->controls) text_px(g->controls, 28.0f * s, y + 7.0f * s, hu, P_PLUM);
    char sound[64];
    snprintf(sound, sizeof(sound), "M SOUND %s   [ ] VOL %d%%",
             a_muted() ? "MUTE" : "ON", a_volume_percent());
    text_px(sound, 28.0f * s, y + 12.0f * s + 8.0f * hu, hs, P_PLUM2);

    char hint[96];
    snprintf(hint, sizeof(hint), "ESC MENU   R RESTART   F11 FULLSCREEN%s",
             (core_two_player() && game_ptr_p2(g)) ? "   2P ON" : "");
    text_px_right(hint, rw - 28.0f * s, y + 12.0f * s + 8.0f * hu, hs, P_PLUM2);
}

static int game_w(const Game *g) { return g->vw ? g->vw : SCREEN_W; }
static int game_h(const Game *g) { return g->vh ? g->vh : SCREEN_H; }

static void calc_game_rect(int sw, int sh, int *dx, int *dy, int *dw, int *dh) {
    int rw = GetScreenWidth(), rh = GetScreenHeight();
    float s = (float)rh / 720.0f;
    if (s < 0.62f) s = 0.62f;
    float top = 46.0f * s;
    float bottom = 44.0f * s;
    int gh = rh - (int)top - (int)bottom;
    int w, h;
    if (fit_mode) {
        float sf = fminf((float)rw / sw, (float)gh / sh);
        w = (int)(sw * sf);
        h = (int)(sh * sf);
    } else {
        int k = rw / sw;
        if (gh / sh < k) k = gh / sh;
        if (k < 1) k = 1;
        w = sw * k; h = sh * k;
    }
    *dw = w; *dh = h;
    *dx = (rw - w) / 2;
    *dy = (int)top + (gh - h) / 2;
}

static void compose_game(RenderTexture2D target, const Game *g, int sw, int sh) {
    int rw = GetScreenWidth(), rh = GetScreenHeight();
    float s = (float)rh / 720.0f;
    if (s < 0.62f) s = 0.62f;
    int gx, gy, dw, dh;
    calc_game_rect(sw, sh, &gx, &gy, &dw, &dh);
    float sx = c_shake_x(), sy = c_shake_y();
    gx += (int)sx; gy += (int)sy;

    draw_pastel_wall(rw, rh, s);

    // Chunky cream bezel around the tube.
    float b = fmaxf(6.0f, 8.0f * s);
    DrawRectangle((int)(gx - b + 4 * s), (int)(gy - b + 5 * s), (int)(dw + b * 2),
                  (int)(dh + b * 2), (Color){ 61, 47, 66, 55 });
    DrawRectangle((int)(gx - b), (int)(gy - b), (int)(dw + b * 2), (int)(dh + b * 2), P_CREAM);
    DrawRectangleLinesEx((Rectangle){ gx - b, gy - b, dw + b * 2, dh + b * 2 },
                         fmaxf(2.0f, 3.0f * s), P_PLUM);
    DrawRectangleLinesEx((Rectangle){ gx - b * 0.5f, gy - b * 0.5f, dw + b, dh + b },
                         fmaxf(1.0f, 1.5f * s), P_PEACH);

    if (crt_ok) BeginShaderMode(crt);
    DrawTexturePro(target.texture,
                   (Rectangle){ 0, 0, (float)sw, (float)-sh },
                   (Rectangle){ (float)gx, (float)gy, (float)dw, (float)dh },
                   (Vector2){ 0, 0 }, 0, WHITE);
    if (crt_ok) EndShaderMode();

    if (!crt_ok) {
        for (int y = gy; y < gy + dh; y += 3) {
            DrawRectangle(gx, y, dw, 1, (Color){ 0, 0, 0, 20 });
        }
    }

    draw_native_hud(g, rw, s);
    draw_native_footer(g, rw, rh, s);
}

// ---------------------------------------------------------------------------
// Audio notice / toast
// ---------------------------------------------------------------------------

static void set_toast(const char *msg) {
    snprintf(toast_msg, sizeof(toast_msg), "%s", msg);
    toast_t = 1.6f;
}

static void draw_toast(void) {
    if (toast_t <= 0) return;
    float a = toast_t > 0.25f ? 1.0f : toast_t / 0.25f;
    int rw = GetScreenWidth(), rh = GetScreenHeight();
    float s = (float)rh / 720.0f;
    int sc = (int)(2.0f * s + 0.5f);
    if (sc < 2) sc = 2;
    int tw = c_text_width(toast_msg, sc) + (int)(28 * s);
    int th = 8 * sc + (int)(18 * s);
    int x = rw - tw - (int)(22 * s), y = rh - th - (int)(60 * s);
    DrawRectangle(x + 4, y + 4, tw, th, (Color){ 61, 47, 66, (unsigned char)(55 * a) });
    DrawRectangle(x, y, tw, th, (Color){ 250, 240, 226, (unsigned char)(240 * a) });
    DrawRectangleLinesEx((Rectangle){ (float)x, (float)y, (float)tw, (float)th },
                         2.0f * s, (Color){ 61, 47, 66, (unsigned char)(255 * a) });
    text_px(toast_msg, (float)x + 14 * s, (float)y + 9 * s, sc,
            (Color){ 61, 47, 66, (unsigned char)(255 * a) });
}

// ---------------------------------------------------------------------------
// Screenshot helpers
// ---------------------------------------------------------------------------

static void launch_game(int i) {
    selected = i;
    games[i]->init();
    mode = 1;
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    c_sfx(SFX_START);
}

// ---------------------------------------------------------------------------
// Bulk recording: drive every game with a simple attract-mode input pattern
// and pipe 1280x720 RGBA frames straight into ffmpeg.
// ---------------------------------------------------------------------------

static Input demo_input(int gi, int f) {
    Input in = { 0 };

    // Start every clip immediately: confirm/action skip intro cards.
    if (f < 4 || f % 90 == 0) in.confirm = true;
    if (f < 2 || f % 24 == 0) in.action = true;
    in.action_down = (f % 48) < 20;

    // The pure-3D games are tunnel/FPS/roof games: weave left and right only.
    // Cycling up/down as well made the ship pin itself to an edge.
    if (gi >= 55) {
        int weave = (f / 40) & 1;
        in.left = weave == 0;
        in.right = weave == 1;
        in.left_pressed = in.left && (f % 40 == 0);
        in.right_pressed = in.right && (f % 40 == 0);
    } else {
        // Hold a direction for most of a second before changing it. The old
        // 0.37 s cycle made 2D characters twitch.
        int dir = (f / 45) % 4;
        in.left = dir == 0;
        in.right = dir == 1;
        in.up = dir == 2;
        in.down = dir == 3;
        in.left_pressed = in.left && (f % 45 == 0);
        in.right_pressed = in.right && (f % 45 == 0);
        in.up_pressed = in.up && (f % 45 == 0);
        in.down_pressed = in.down && (f % 45 == 0);
    }

    // Pointer games: one click on a slow cycle, not a held button every frame.
    if (f % 48 == 0) {
        static const int gx[6] = { 120, 240, 360, 180, 300, 240 };
        static const int gy[6] = { 70, 135, 200, 100, 170, 135 };
        int k = (f / 48) % 6;
        in.mouse_left = true;
        in.mouse_down = true;
        in.mouse_gx = (float)gx[k];
        in.mouse_gy = (float)gy[k];
    }

    // mouse_x is normalised 0..1 in core_input(). A smooth lane target keeps
    // Sky Drift and other mouse-steered games on the road instead of slamming
    // to the edge and falling off.
    in.mouse_x = 0.5f + 0.28f * sinf((float)f * 0.045f);
    in.mouse_moved = true;

    // Give action games one recovery from a game-over screen mid-clip.
    if (f == 150) in.restart = true;
    return in;
}

static int record_games(const char *out, int start, int count, int frames) {
    if (count <= 0 || start < 0 || start >= game_count || frames <= 0) return 1;
    if (start + count > game_count) count = game_count - start;

    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280, 720, "1MB Arcade - record");
    SetWindowSize(1280, 720);
    SetTargetFPS(0);
    fit_mode = false; // integer scale: uniform pixel steps, no shimmer
    core_init();
    a_init();
    make_sky_preview();
    crt = LoadShaderFromMemory(CRT_VS, CRT_FS);
    crt_ok = crt.id != 0;

    RenderTexture2D target = LoadRenderTexture(SCREEN_W, SCREEN_H);
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
    RenderTexture2D target_hi = LoadRenderTexture(960, 540);
    SetTextureFilter(target_hi.texture, TEXTURE_FILTER_BILINEAR);

    char cmd[1200];
    snprintf(cmd, sizeof(cmd),
             "ffmpeg -hide_banner -loglevel error -y -f rawvideo -pix_fmt rgba "
             "-s 1280x720 -r 60 -i - -an -c:v libopenh264 -b:v 10M -g 60 "
             "-pix_fmt yuv420p -movflags +faststart \"%s\"", out);
#ifdef _WIN32
    FILE *pipe = popen(cmd, "wb");
#else
    FILE *pipe = popen(cmd, "w");
#endif
    if (!pipe) {
        fprintf(stderr, "record: cannot start ffmpeg\n");
        CloseWindow();
        return 1;
    }

    unsigned long long bytes = 0;
    for (int gi = start; gi < start + count; gi++) {
        const Game *g = games[gi];
        selected = gi;
        g->init();

        for (int f = 0; f < frames; f++) {
            Input in = demo_input(gi, f);
            g->update(in, 1.0f / 60.0f);

            int gw = game_w(g), gh = game_h(g);
            RenderTexture2D rt = (gw > SCREEN_W) ? target_hi : target;
            BeginTextureMode(rt);
            ClearBackground(C_BG);
            g->draw();
            EndTextureMode();

            BeginDrawing();
            compose_game(rt, g, gw, gh);

            char badge[32];
            snprintf(badge, sizeof(badge), "%d/%d", gi + 1, game_count);
            int tw = MeasureText(badge, 20) + 24;
            int rw = GetScreenWidth(), rh = GetScreenHeight();
            int bx = rw - tw - 18, by = rh - 78;
            DrawRectangle(bx, by, tw, 30, Fade(BLACK, 0.50f));
            DrawText(badge, bx + 10, by + 5, 20, RAYWHITE);
            EndDrawing();

            Image img = LoadImageFromScreen();
            if (img.data && img.width > 0 && img.height > 0) {
                fwrite(img.data, 1, (size_t)img.width * img.height * 4, pipe);
                bytes += (unsigned long long)img.width * img.height * 4;
            }
            UnloadImage(img);
        }
        TraceLog(LOG_INFO, "recorded %d/%d %s", gi + 1, game_count, g->title);
    }

    pclose(pipe);
    TraceLog(LOG_INFO, "recorded %llu bytes to %s", bytes, out);

    UnloadRenderTexture(target);
    UnloadRenderTexture(target_hi);
    if (sky_preview_ok) UnloadRenderTexture(sky_preview);
    if (crt_ok) UnloadShader(crt);
    a_shutdown();
    CloseWindow();
    return 0;
}

int main(int argc, char **argv) {
    const char *wshot = NULL;
    const char *out = "screenshots/shot.png";
    const char *record_out = "screenshots/all-games.mp4";
    bool fullscreen = false;
    bool do_record = false;
    int frames = 90;
    int record_frames = 180;
    int record_start = 0;
    int record_count = game_count;
    int start_select = -1;
    bool start_two = false;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--window-shot") && i + 1 < argc) wshot = argv[++i];
        else if (!strcmp(argv[i], "--fullscreen")) fullscreen = true;
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--select") && i + 1 < argc) start_select = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--two")) start_two = true;
        else if (!strcmp(argv[i], "--record-all")) do_record = true;
        else if (!strcmp(argv[i], "--record-out") && i + 1 < argc) record_out = argv[++i];
        else if (!strcmp(argv[i], "--record-frames") && i + 1 < argc) record_frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--record-start") && i + 1 < argc) record_start = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--record-count") && i + 1 < argc) record_count = atoi(argv[++i]);
    }
    if (start_select >= 0 && start_select < game_count) selected = start_select;
    if (do_record) return record_games(record_out, record_start, record_count, record_frames);

    if (wshot) {
        SetConfigFlags(FLAG_VSYNC_HINT);
        InitWindow(1280, 720, "1MB Arcade - window shot");
        SetTargetFPS(60);
        if (fullscreen) ToggleBorderlessWindowed();
        core_init();
        if (start_two) core_toggle_two_player();
        make_sky_preview();
        crt = LoadShaderFromMemory(CRT_VS, CRT_FS);
        crt_ok = crt.id != 0;

        const Game *g = &GAME_PADDLE;
        bool game = strcmp(wshot, "menu") != 0;
        if (!strcmp(wshot, "snake")) g = &GAME_SNAKE;
        if (!strcmp(wshot, "blockdrop")) g = &GAME_BLOCKDROP;
        if (!strcmp(wshot, "skydrift")) g = &GAME_SKYDRIFT;
        if (!strcmp(wshot, "brick")) g = &GAME_BRICK;
        if (!strcmp(wshot, "merge")) g = &GAME_MERGE;
        if (!strcmp(wshot, "mine")) g = &GAME_MINE;
        if (!strcmp(wshot, "blackjack")) g = &GAME_BLACKJACK;
        if (!strcmp(wshot, "rock")) g = &GAME_ROCK;
        if (!strcmp(wshot, "invaders")) g = &GAME_INVADERS;
        if (!strcmp(wshot, "hopper")) g = &GAME_HOPPER;
        if (!strcmp(wshot, "gem")) g = &GAME_GEM;
        if (!strcmp(wshot, "lights")) g = &GAME_LIGHTS;
        if (!strcmp(wshot, "simon")) g = &GAME_SIMON;
        if (!strcmp(wshot, "sokoban")) g = &GAME_SOKOBAN;
        if (!strcmp(wshot, "jump")) g = &GAME_JUMP;
        if (!strcmp(wshot, "star")) g = &GAME_STAR;
        if (!strcmp(wshot, "dig")) g = &GAME_DIG;
        if (!strcmp(wshot, "racer")) g = &GAME_RACER;
        if (!strcmp(wshot, "sudoku")) g = &GAME_SUDOKU;
        if (!strcmp(wshot, "tower")) g = &GAME_TOWER;
        if (!strcmp(wshot, "checkers")) g = &GAME_CHECKERS;
        if (!strcmp(wshot, "reversi")) g = &GAME_REVERSI;
        if (!strcmp(wshot, "connect")) g = &GAME_CONNECT;
        if (!strcmp(wshot, "sea")) g = &GAME_SEA;
        if (!strcmp(wshot, "minx")) g = &GAME_MINEXL;
        if (!strcmp(wshot, "dice")) g = &GAME_DICE;
        if (!strcmp(wshot, "word")) g = &GAME_WORD;
        if (!strcmp(wshot, "nonogram")) g = &GAME_NONOGRAM;
        if (!strcmp(wshot, "hearts")) g = &GAME_HEARTS;
        if (!strcmp(wshot, "pyramid")) g = &GAME_PYRAMID;
        if (!strcmp(wshot, "fish")) g = &GAME_FISH;
        if (!strcmp(wshot, "stack")) g = &GAME_STACK;
        if (!strcmp(wshot, "bounce")) g = &GAME_BOUNCE;
        if (!strcmp(wshot, "boom")) g = &GAME_BOOM;
        if (!strcmp(wshot, "rhythm")) g = &GAME_RHYTHM;
        if (!strcmp(wshot, "dungeon")) g = &GAME_DUNGEON;
        if (!strcmp(wshot, "cafe")) g = &GAME_CAFE;
        if (!strcmp(wshot, "garden")) g = &GAME_GARDEN;
        if (!strcmp(wshot, "onedungeon")) g = &GAME_ONEDUNGEON;
        if (!strcmp(wshot, "lift")) g = &GAME_LIFT;
        if (!strcmp(wshot, "tictactoe")) g = &GAME_TICTACTOE;
        if (!strcmp(wshot, "memory")) g = &GAME_MEMORY;
        if (!strcmp(wshot, "dots")) g = &GAME_DOTS;
        if (!strcmp(wshot, "snakes")) g = &GAME_SNAKES;
        if (!strcmp(wshot, "mancala")) g = &GAME_MANCALA;
        if (!strcmp(wshot, "gofish")) g = &GAME_GOFISH;
        if (!strcmp(wshot, "oldmaid")) g = &GAME_OLDMAID;
        if (!strcmp(wshot, "domino")) g = &GAME_DOMINO;
        if (!strcmp(wshot, "morris")) g = &GAME_MORRIS;
        if (!strcmp(wshot, "hellbyte")) g = &GAME_HELLBYTE;
        if (!strcmp(wshot, "bytecity")) g = &GAME_BYTECITY;
        if (!strcmp(wshot, "lum")) g = &GAME_LUM;
        if (!strcmp(wshot, "borrow")) g = &GAME_BORROW;
        if (!strcmp(wshot, "mugshot")) g = &GAME_MUGSHOT;
        if (!strcmp(wshot, "nullsector")) g = &GAME_NULLSECTOR;
        if (!strcmp(wshot, "gravityrun")) g = &GAME_GRAVITYRUN;
        if (!strcmp(wshot, "ironbloom")) g = &GAME_IRONBLOOM;
        if (!strcmp(wshot, "deepsix")) g = &GAME_DEEPSIX;
        if (!strcmp(wshot, "skyline")) g = &GAME_SKYLINE;
        if (!strcmp(wshot, "ashfall")) g = &GAME_ASHFALL;
        if (!strcmp(wshot, "tidebreak")) g = &GAME_TIDEBREAK;
        if (!strcmp(wshot, "staticsaint")) g = &GAME_STATICSAINT;
        if (!strcmp(wshot, "glasswarden")) g = &GAME_GLASSWARDEN;
        if (!strcmp(wshot, "lastlamp")) g = &GAME_LASTLAMP;
        if (!strcmp(wshot, "mossknight")) g = &GAME_MOSSKNIGHT;
        if (!strcmp(wshot, "tincourier")) g = &GAME_TINCOURIER;
        if (!strcmp(wshot, "dunetow")) g = &GAME_DUNETOW;
        if (!strcmp(wshot, "crownrust")) g = &GAME_CROWNRUST;
        if (!strcmp(wshot, "orchard9")) g = &GAME_ORCHARD9;
        if (!strcmp(wshot, "room404")) g = &GAME_ROOM404;
        if (!strcmp(wshot, "saltmachine")) g = &GAME_SALTMACHINE;
        if (!strcmp(wshot, "lightwell")) g = &GAME_LIGHTWELL;
        if (!strcmp(wshot, "deeparchive")) g = &GAME_DEEPARCHIVE;
        if (!strcmp(wshot, "tinygiant")) g = &GAME_TINYGIANT;
        if (!strcmp(wshot, "dustrun")) g = &GAME_DUSTRUN;
        if (!strcmp(wshot, "hulldiver")) g = &GAME_HULLDIVER;
        if (!strcmp(wshot, "maglev")) g = &GAME_MAGLEV;
        if (!strcmp(wshot, "orbitscoop")) g = &GAME_ORBITSCOOP;
        if (!strcmp(wshot, "towerlift")) g = &GAME_TOWERLIFT;
        if (!strcmp(wshot, "nightshift3d")) g = &GAME_NIGHTSHIFT3D;
        if (!strcmp(wshot, "hollowfloor")) g = &GAME_HOLLOWFLOOR;
        if (!strcmp(wshot, "signallost")) g = &GAME_SIGNALLOST;
        if (!strcmp(wshot, "tenant")) g = &GAME_TENANT;
        if (!strcmp(wshot, "coldroom")) g = &GAME_COLDROOM;
        if (!strcmp(wshot, "zerogfootball")) g = &GAME_ZEROGFOOTBALL;
        if (!strcmp(wshot, "dronederby")) g = &GAME_DRONEDERBY;
        if (!strcmp(wshot, "splashcourt")) g = &GAME_SPLASHCOURT;
        if (!strcmp(wshot, "ringtoss")) g = &GAME_RINGTOSS;
        if (!strcmp(wshot, "bowling3d")) g = &GAME_BOWLING3D;
        if (!strcmp(wshot, "antenna")) g = &GAME_ANTENNA;
        if (!strcmp(wshot, "swarmgarden")) g = &GAME_SWARM_GARDEN;
        if (!strcmp(wshot, "bridgebuilder")) g = &GAME_BRIDGE_BUILDER;
        if (!strcmp(wshot, "signaltower")) g = &GAME_SIGNAL_TOWER;
        if (!strcmp(wshot, "foundry")) g = &GAME_FOUNDRY;
        if (!strcmp(wshot, "mothmuseum")) g = &GAME_MOTHMUSEUM;
        if (!strcmp(wshot, "papermoon")) g = &GAME_PAPERMOON;
        if (!strcmp(wshot, "tapeloop")) g = &GAME_TAPELOOP;
        if (!strcmp(wshot, "smallgod")) g = &GAME_SMALLGOD;
        if (!strcmp(wshot, "lastwindow")) g = &GAME_LASTWINDOW;

        int gw = game_w(g), gh = game_h(g);
        RenderTexture2D target = LoadRenderTexture(gw, gh);
        SetTextureFilter(target.texture, gw > SCREEN_W ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
        if (game) {
            g->init();
            for (int i = 0; i < frames; i++) {
                Input in = { 0 };
                if (g == &GAME_BLACKJACK && i == 0) in.confirm = true;
                if (g == &GAME_STAR) {
                    in.action_down = true;
                    in.left = (i / 70) & 1;
                    in.right = !in.left;
                }
                if (g == &GAME_TOWER) {
                    if (i == 20) { in.mouse_left = true; in.mouse_gx = 105; in.mouse_gy = 15; }
                    if (i == 24) in.two = true;
                    if (i == 25) { in.mouse_left = true; in.mouse_gx = 165; in.mouse_gy = 105; }
                }
                if (g == &GAME_TICTACTOE) {
                    if (i == 2) { in.mouse_left = true; in.mouse_gx = 240; in.mouse_gy = 133; }
                    if (i == 45) { in.mouse_left = true; in.mouse_gx = 292; in.mouse_gy = 185; }
                    if (i == 90 && core_two_player()) {
                        in.mouse_left = true; in.mouse_gx = 240; in.mouse_gy = 81;
                    }
                }
                if (g == &GAME_DOTS) {
                    if (i == 2) { in.mouse_left = true; in.mouse_gx = 160; in.mouse_gy = 32; }
                    if (i == 45) { in.mouse_left = true; in.mouse_gx = 140; in.mouse_gy = 52; }
                    if (i == 90) { in.mouse_left = true; in.mouse_gx = 200; in.mouse_gy = 32; }
                }
                if (g == &GAME_DOMINO && i == 2) {
                    in.mouse_left = true; in.mouse_gx = 143; in.mouse_gy = 223;
                }
                if (g == &GAME_BYTECITY) {
                    if (i == 2) in.confirm = true;
                    if (i > 30) { in.up = true; in.right = ((i / 70) & 1) != 0; }
                }
                if (g == &GAME_MORRIS) {
                    if (i == 2) { in.mouse_left = true; in.mouse_gx = 188; in.mouse_gy = 83; }
                    if (i == 50) { in.mouse_left = true; in.mouse_gx = 214; in.mouse_gy = 109; }
                    if (core_two_player() && i == 100) { in.mouse_left = true; in.mouse_gx = 266; in.mouse_gy = 83; }
                    if (core_two_player() && i == 150) { in.mouse_left = true; in.mouse_gx = 266; in.mouse_gy = 109; }
                    if (core_two_player() && i == 200) { in.mouse_left = true; in.mouse_gx = 344; in.mouse_gy = 83; }
                    if (core_two_player() && i == 260) { in.mouse_left = true; in.mouse_gx = 214; in.mouse_gy = 109; }
                }
                g->update(in, 1.0f / 60.0f);
            }
            BeginTextureMode(target);
            ClearBackground(C_BG);
            g->draw();
            EndTextureMode();
        }

        for (int i = 0; i < 2; i++) {
            BeginDrawing();
            if (game) compose_game(target, g, gw, gh);
            else draw_menu_native();
            EndDrawing();
        }
#ifndef _WIN32
        TakeScreenshot(out);
#endif

        UnloadRenderTexture(target);
        if (sky_preview_ok) UnloadRenderTexture(sky_preview);
        if (crt_ok) UnloadShader(crt);
        CloseWindow();
        return 0;
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "1MB Arcade - Classic Lab");
    SetWindowMinSize(960, 540);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    core_init();
    if (start_two) core_toggle_two_player();
    a_init();
    make_sky_preview();

    // Keep a safe logical window size; F11 uses the monitor. Do not size from
    // physical monitor pixels: on HiDPI that can exceed the logical screen.
    SetWindowSize(1280, 720);

    crt = LoadShaderFromMemory(CRT_VS, CRT_FS);
    crt_ok = crt.id != 0;

    RenderTexture2D target = LoadRenderTexture(SCREEN_W, SCREEN_H);
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
    RenderTexture2D target_hi = LoadRenderTexture(960, 540);
    SetTextureFilter(target_hi.texture, TEXTURE_FILTER_BILINEAR);

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
        if (IsKeyPressed(KEY_F10)) fit_mode = !fit_mode;

        Input in = core_input();
        float dt = core_dt();
        c_shake_update(dt);

        {
            int gw = game_w(games[selected]), gh = game_h(games[selected]);
            int gx, gy, dw, dh;
            calc_game_rect(gw, gh, &gx, &gy, &dw, &dh);
            Vector2 mp = GetMousePosition();
            if (mp.x >= gx && mp.x < gx + dw && mp.y >= gy && mp.y < gy + dh) {
                in.mouse_gx = (mp.x - gx) * (float)gw / (float)dw;
                in.mouse_gy = (mp.y - gy) * (float)gh / (float)dh;
            }
        }

        if (in.mute) {
            a_toggle_mute();
            set_toast(a_muted() ? "MUTED" : "SOUND ON");
        }
        if (in.vol_up) {
            a_volume_up();
            snprintf(toast_msg, sizeof(toast_msg), "VOL %d%%", a_volume_percent());
            toast_t = 1.6f;
        }
        if (in.vol_down) {
            a_volume_down();
            snprintf(toast_msg, sizeof(toast_msg), "VOL %d%%", a_volume_percent());
            toast_t = 1.6f;
        }
        if (toast_t > 0) toast_t -= dt;

        if (mode == 0) {
            if (in.back) break;

            MenuLayout l = menu_layout();
            Vector2 mp = GetMousePosition();
            Vector2 md = GetMouseDelta();
            int hover = menu_hit(mp, &l);
            if (in.toggle_2p) {
                core_toggle_two_player();
                set_toast(core_two_player() ? "2P MODE ON" : "2P MODE OFF");
                c_sfx(SFX_CONFIRM);
            }
            int prev = selected;
            if (hover >= 0 && (fabsf(md.x) + fabsf(md.y) > 0.5f)) selected = hover;

            float wheel = GetMouseWheelMove();
            if (wheel > 0) selected = (selected + game_count - 1) % game_count;
            if (wheel < 0) selected = (selected + 1) % game_count;

            if (in.left_pressed || in.up_pressed) selected = (selected + game_count - 1) % game_count;
            if (in.right_pressed || in.down_pressed) selected = (selected + 1) % game_count;
            if (selected != prev) c_sfx(SFX_SELECT);

            if (in.one) { c_sfx(SFX_CONFIRM); launch_game(0); }
            else if (in.two) { c_sfx(SFX_CONFIRM); launch_game(1); }
            else if (in.three) { c_sfx(SFX_CONFIRM); launch_game(2); }
            else if (in.four) { c_sfx(SFX_CONFIRM); launch_game(3); }
            else if (in.five) { c_sfx(SFX_CONFIRM); launch_game(4); }
            else if (in.six) { c_sfx(SFX_CONFIRM); launch_game(5); }
            else if (in.seven) { c_sfx(SFX_CONFIRM); launch_game(6); }
            else if (in.eight) { c_sfx(SFX_CONFIRM); launch_game(7); }
            else if (in.nine) { c_sfx(SFX_CONFIRM); launch_game(8); }
            else if (in.zero) { c_sfx(SFX_CONFIRM); launch_game(9); }
            else if (in.confirm || in.action) { c_sfx(SFX_CONFIRM); launch_game(selected); }
            else if (hover >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                c_sfx(SFX_CONFIRM);
                launch_game(hover);
            }

            SetMouseCursor(hover >= 0 ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

            if (mode == 0) {
                BeginDrawing();
                draw_menu_native();
                draw_toast();
                EndDrawing();
            }
        }

        if (mode == 1) {
            if (in.back) {
                mode = 0;
            } else {
                if (in.restart) games[selected]->init();
                games[selected]->update(in, dt);
                int gw = game_w(games[selected]);
                RenderTexture2D rt = (gw > SCREEN_W) ? target_hi : target;
                BeginTextureMode(rt);
                ClearBackground(C_BG);
                games[selected]->draw();
                EndTextureMode();
            }

            int gw = game_w(games[selected]), gh = game_h(games[selected]);
            RenderTexture2D rt = (gw > SCREEN_W) ? target_hi : target;
            BeginDrawing();
            if (mode == 0) draw_menu_native();
            else compose_game(rt, games[selected], gw, gh);
            draw_toast();
            EndDrawing();
        }
    }

    UnloadRenderTexture(target);
    UnloadRenderTexture(target_hi);
    if (sky_preview_ok) UnloadRenderTexture(sky_preview);
    if (crt_ok) UnloadShader(crt);
    a_shutdown();
    CloseWindow();
    return 0;
}
