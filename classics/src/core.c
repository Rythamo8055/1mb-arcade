#include "core.h"
#include "font8x8.h"
#include <math.h>
#include <string.h>

Color C_BG      = { 10, 11, 18, 255 };
Color C_PANEL   = { 21, 24, 36, 255 };
Color C_TEXT    = { 243, 239, 230, 255 };
Color C_DIM     = { 118, 120, 138, 255 };
Color C_ACCENT  = { 255, 209, 102, 255 };
Color C_ACCENT2 = { 91, 192, 190, 255 };
Color C_DANGER  = { 255, 107, 107, 255 };
Color C_GREEN   = { 102, 230, 153, 255 };
Color C_BLUE    = { 91, 150, 255, 255 };

Color P_CREAM    = { 250, 240, 226, 255 };
Color P_CREAM2   = { 235, 219, 201, 255 };
Color P_PLUM     = { 61, 47, 66, 255 };
Color P_PLUM2    = { 101, 82, 108, 255 };
Color P_PEACH    = { 244, 177, 155, 255 };
Color P_MINT     = { 168, 216, 201, 255 };
Color P_LAVENDER = { 190, 174, 221, 255 };
Color P_BUTTER   = { 246, 214, 145, 255 };
Color P_SKY      = { 176, 220, 226, 255 };
Color P_ROSE     = { 226, 142, 150, 255 };
Color P_SAGE     = { 128, 168, 146, 255 };

static unsigned rng_state = 0x9e3779b9u;
static Texture2D font_tex;
static bool font_ready;
static float shake_mag, shake_t, shake_phase;
static const unsigned char zero_glyph[8] = { 0x3C, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00 };

void core_init(void) {
    core_seed(0x9e3779b9u);
    if (font_ready) return;
    Image img = GenImageColor(128, 64, BLANK);
    for (int g = 0; g < 128; g++) {
        for (int row = 0; row < 8; row++) {
            unsigned char bits = (g == '0') ? zero_glyph[row] : (unsigned char)font8x8_basic[g][row];
            for (int col = 0; col < 8; col++) {
                if (bits & (1 << col)) {
                    ImageDrawPixel(&img, (g % 16) * 8 + col, (g / 16) * 8 + row, WHITE);
                }
            }
        }
    }
    font_tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(font_tex, TEXTURE_FILTER_POINT);
    font_ready = font_tex.id != 0;
}

void core_seed(unsigned s) {
    rng_state = s ? s : 1;
}

unsigned core_rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

float core_clamp(float v, float a, float b) {
    return v < a ? a : v > b ? b : v;
}

float core_dt(void) {
    float dt = GetFrameTime();
    if (dt > 0.05f) dt = 0.05f;
    if (dt < 0.0f) dt = 0.0f;
    return dt;
}

static bool two_player;
static Input p2_in;

bool core_two_player(void) { return two_player; }
void core_toggle_two_player(void) { two_player = !two_player; }
Input core_p2_input(void) { return p2_in; }

Input core_input(void) {
    Input in = { 0 };
    bool two = two_player;
    in.left  = IsKeyDown(KEY_LEFT)  || (!two && IsKeyDown(KEY_A));
    in.right = IsKeyDown(KEY_RIGHT) || (!two && IsKeyDown(KEY_D));
    in.up    = IsKeyDown(KEY_UP)    || (!two && IsKeyDown(KEY_W));
    in.down  = IsKeyDown(KEY_DOWN)  || (!two && IsKeyDown(KEY_S));

    in.left_pressed  = IsKeyPressed(KEY_LEFT)  || (!two && IsKeyPressed(KEY_A));
    in.right_pressed = IsKeyPressed(KEY_RIGHT) || (!two && IsKeyPressed(KEY_D));
    in.up_pressed    = IsKeyPressed(KEY_UP)    || (!two && IsKeyPressed(KEY_W));
    in.down_pressed  = IsKeyPressed(KEY_DOWN)  || (!two && IsKeyPressed(KEY_S));

    in.action    = IsKeyPressed(KEY_SPACE);
    in.action_down = IsKeyDown(KEY_SPACE);
    in.confirm   = IsKeyPressed(KEY_ENTER);
    in.rotate_cw = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_X);
    in.rotate_ccw = IsKeyPressed(KEY_Z);
    in.hold      = IsKeyPressed(KEY_C);
    in.restart   = IsKeyPressed(KEY_R);
    in.back      = IsKeyPressed(KEY_ESCAPE);
    in.one       = IsKeyPressed(KEY_ONE)   || IsKeyPressed(KEY_KP_1);
    in.two       = IsKeyPressed(KEY_TWO)   || IsKeyPressed(KEY_KP_2);
    in.three     = IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3);
    in.four      = IsKeyPressed(KEY_FOUR)  || IsKeyPressed(KEY_KP_4);
    in.five      = IsKeyPressed(KEY_FIVE)  || IsKeyPressed(KEY_KP_5);
    in.six       = IsKeyPressed(KEY_SIX)   || IsKeyPressed(KEY_KP_6);
    in.seven     = IsKeyPressed(KEY_SEVEN) || IsKeyPressed(KEY_KP_7);
    in.eight     = IsKeyPressed(KEY_EIGHT) || IsKeyPressed(KEY_KP_8);
    in.nine      = IsKeyPressed(KEY_NINE)  || IsKeyPressed(KEY_KP_9);
    in.zero      = IsKeyPressed(KEY_ZERO)  || IsKeyPressed(KEY_KP_0);
    in.h_key     = IsKeyPressed(KEY_H);
    in.s_key     = IsKeyPressed(KEY_S);
    in.d_key     = IsKeyPressed(KEY_D);
    in.p_key     = IsKeyPressed(KEY_P);
    Vector2 md = GetMouseDelta();
    in.mouse_x   = GetScreenWidth() > 0 ? GetMousePosition().x / (float)GetScreenWidth() : 0.5f;
    in.mouse_down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    in.mouse_moved = fabsf(md.x) + fabsf(md.y) > 0.5f;
    in.mouse_left = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    in.mouse_right = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    in.mouse_gx = -1; in.mouse_gy = -1;
    in.mute      = IsKeyPressed(KEY_M);
    in.vol_up    = IsKeyPressed(KEY_RIGHT_BRACKET) || IsKeyPressed(KEY_EQUAL);
    in.vol_down  = IsKeyPressed(KEY_LEFT_BRACKET)  || IsKeyPressed(KEY_MINUS);
    in.toggle_2p = IsKeyPressed(KEY_T);

    p2_in = (Input){ 0 };
    p2_in.left = IsKeyDown(KEY_A);
    p2_in.right = IsKeyDown(KEY_D);
    p2_in.up = IsKeyDown(KEY_W);
    p2_in.down = IsKeyDown(KEY_S);
    p2_in.left_pressed = IsKeyPressed(KEY_A);
    p2_in.right_pressed = IsKeyPressed(KEY_D);
    p2_in.up_pressed = IsKeyPressed(KEY_W);
    p2_in.down_pressed = IsKeyPressed(KEY_S);
    p2_in.action = IsKeyPressed(KEY_F);
    p2_in.action_down = IsKeyDown(KEY_F);
    p2_in.confirm = IsKeyPressed(KEY_G);
    p2_in.restart = IsKeyPressed(KEY_R);
    p2_in.back = IsKeyPressed(KEY_ESCAPE);
    p2_in.mouse_gx = -1;
    p2_in.mouse_gy = -1;
    return in;
}

void c_rect(float x, float y, float w, float h, Color c) {
    DrawRectangleRec((Rectangle){ x, y, w, h }, c);
}

void c_rect_lines(float x, float y, float w, float h, float t, Color c) {
    DrawRectangleLinesEx((Rectangle){ x, y, w, h }, t, c);
}

void c_circle(float x, float y, float r, Color c) {
    DrawCircleV((Vector2){ x, y }, r, c);
}

void c_line(float x0, float y0, float x1, float y1, Color c) {
    DrawLineV((Vector2){ x0, y0 }, (Vector2){ x1, y1 }, c);
}

int c_text_width(const char *s, int scale) {
    if (scale < 1) scale = 1;
    return (int)strlen(s) * 8 * scale;
}

void c_text_scale(const char *s, float x, float y, int scale, Color c) {
    if (scale < 1) scale = 1;
    if (!font_ready) {
        DrawText(s, (int)x + 1, (int)y + 1, 8 * scale, (Color){ 0, 0, 0, 130 });
        DrawText(s, (int)x, (int)y, 8 * scale, c);
        return;
    }
    int cx = (int)x, cy = (int)y;
    int sh = scale >= 4 ? 2 : 1;
    for (const char *p = s; *p; p++) {
        unsigned char ch = (unsigned char)*p;
        if (ch < 32 || ch > 126) ch = '?';
        int gx = (ch % 16) * 8, gy = (ch / 16) * 8;
        DrawTexturePro(font_tex, (Rectangle){ gx, gy, 8, 8 },
                       (Rectangle){ cx + (float)sh, cy + (float)sh, 8.0f * scale, 8.0f * scale },
                       (Vector2){ 0, 0 }, 0, (Color){ 0, 0, 0, 140 });
        DrawTexturePro(font_tex, (Rectangle){ gx, gy, 8, 8 },
                       (Rectangle){ cx, cy, 8.0f * scale, 8.0f * scale },
                       (Vector2){ 0, 0 }, 0, c);
        cx += 8 * scale;
    }
}

void c_text(const char *s, float x, float y, int size, Color c) {
    int scale = size >= 24 ? 3 : size >= 12 ? 2 : 1;
    c_text_scale(s, x, y, scale, c);
}

void c_text_center_scale(const char *s, float cx, float y, int scale, Color c) {
    c_text_scale(s, cx - c_text_width(s, scale) * 0.5f, y, scale, c);
}

void c_text_center(const char *s, float cx, float y, int size, Color c) {
    int scale = size >= 24 ? 3 : size >= 12 ? 2 : 1;
    c_text_center_scale(s, cx, y, scale, c);
}

void c_bar(float x, float y, float w, float h, float v, Color fg, Color bg) {
    if (v < 0) v = 0;
    if (v > 1) v = 1;
    c_rect(x, y, w, h, bg);
    c_rect(x, y, w * v, h, fg);
}

void c_panel(float x, float y, float w, float h) {
    DrawRectangleRounded((Rectangle){ x, y, w, h }, 0.12f, 6, C_PANEL);
    DrawRectangleRoundedLinesEx((Rectangle){ x, y, w, h }, 0.12f, 6, 1, (Color){ 43, 47, 66, 255 });
}

void c_shake(float amount) {
    if (amount > shake_mag) shake_mag = amount;
    if (shake_t < 0.18f) shake_t = 0.18f;
}

void c_shake_update(float dt) {
    if (shake_t > 0) {
        shake_t -= dt;
        shake_phase += dt * 93.0f;
        if (shake_t <= 0) { shake_t = 0; shake_mag = 0; }
    }
}

float c_shake_x(void) {
    return shake_t > 0 ? sinf(shake_phase) * shake_mag : 0;
}

float c_shake_y(void) {
    return shake_t > 0 ? cosf(shake_phase * (71.0f / 93.0f)) * shake_mag : 0;
}

void c_scanlines(void) {
    Color line = { 0, 0, 0, 28 };
    for (int y = 0; y < SCREEN_H; y += 3) {
        DrawRectangle(0, y, SCREEN_W, 1, line);
    }
}

void c_sfx(int id) {
    a_play(id);
}
