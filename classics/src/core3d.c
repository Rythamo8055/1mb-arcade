#include "kits/threed.h"
#include "rlgl.h"
#include <string.h>

static unsigned thash(int x, int y, int s) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static void put(Image *im, int x, int y, int r, int g, int b) {
    if (x < 0 || x >= im->width || y < 0 || y >= im->height) return;
    unsigned char *p = (unsigned char *)im->data + (y * im->width + x) * 4;
    p[0] = (unsigned char)(r < 0 ? 0 : r > 255 ? 255 : r);
    p[1] = (unsigned char)(g < 0 ? 0 : g > 255 ? 255 : g);
    p[2] = (unsigned char)(b < 0 ? 0 : b > 255 ? 255 : b);
    p[3] = 255;
}

static Texture2D finish(Image im) {
    Texture2D t = LoadTextureFromImage(im);
    SetTextureFilter(t, TEXTURE_FILTER_POINT);
    SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    UnloadImage(im);
    return t;
}

static void tex_null(int slot, Image *im) {
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        unsigned h = thash(x, y, 11 + slot);
        int n = (int)(h & 15);
        int r, g, b;
        if (slot == 0) {
            r = 30 + n / 2; g = 34 + n / 2; b = 42 + n / 2;
            if (x % 8 == 0 || y % 8 == 0) { r = 20; g = 22; b = 28; }
            if (x % 16 == 4 && y % 16 == 4) { r = 190; g = 168; b = 96; }
            if (h % 97 == 0) { r += 16; g += 14; b += 12; }
        } else if (slot == 1) {
            r = 44 + n / 2; g = 40 + n / 2; b = 54 + n / 2;
            if (y % 16 < 1 || x % 16 < 1) { r = 22; g = 22; b = 30; }
            if (x % 16 == 3 && (y % 8 < 2)) { r = 94; g = 176; b = 184; }
            if (x % 16 == 12 && (y % 8 > 5)) { r = 196; g = 112; b = 122; }
            if (y % 8 == 0) { r += 8; g += 8; b += 8; }
        } else if (slot == 2) {
            int stripe = ((x + y) % 16) < 8;
            r = stripe ? 236 : 54; g = stripe ? 198 : 42; b = stripe ? 92 : 42;
            if (y < 2 || y > 29) { r = 30; g = 26; b = 30; }
            if (x % 16 == 0) { r = 26; g = 24; b = 28; }
        } else {
            r = 34 + n / 2; g = 30 + n / 2; b = 40 + n / 2;
            if ((x - 16) * (x - 16) + (y - 16) * (y - 16) < 10) { r = 170; g = 100; b = 110; }
            if (x % 8 == 0 || y % 8 == 0) { r = 24; g = 22; b = 28; }
        }
        put(im, x, y, r, g, b);
    }
}

static void tex_gate(int slot, Image *im) {
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        unsigned h = thash(x, y, 37 + slot);
        int n = (int)(h & 15);
        int r, g, b;
        if (slot == 0) {
            r = 26 + n / 3; g = 22 + n / 3; b = 44 + n / 3;
            if (x % 8 == 0 || y % 8 == 0) { r = 14; g = 12; b = 26; }
            if (x % 8 == 3 && y % 8 == 3) { r = 98; g = 186; b = 194; }
        } else if (slot == 1) {
            r = 32 + n / 3; g = 28 + n / 3; b = 52 + n / 3;
            if (x % 16 < 2) { r = 14; g = 12; b = 28; }
            if (x % 16 == 13) { r = 88; g = 174; b = 188; }
            if (y % 16 < 1) { r = 18; g = 16; b = 32; }
            if (y % 8 == 4 && x % 8 < 1 && h % 3 == 0) { r = 188; g = 148; b = 212; }
        } else if (slot == 2) {
            int stripe = ((x + y) % 12) < 6;
            r = stripe ? 226 : 54; g = stripe ? 150 : 42; b = stripe ? 176 : 48;
            if (y < 2 || y > 29) { r = 26; g = 22; b = 38; }
        } else {
            r = 24 + n / 3; g = 26 + n / 3; b = 48 + n / 3;
            if (x % 8 == 2 || y % 8 == 2) { r = 80; g = 180; b = 190; }
            if (x % 8 == 5 && y % 8 == 5) { r = 210; g = 190; b = 110; }
        }
        put(im, x, y, r, g, b);
    }
}

static void tex_garden(int slot, Image *im) {
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        unsigned h = thash(x, y, 73 + slot);
        int n = (int)(h & 15);
        int r, g, b;
        if (slot == 0) {
            r = 38 + n / 2; g = 56 + n / 2; b = 38 + n / 3;
            if (h % 37 == 0) { r = 26; g = 38; b = 28; }
            if (h % 181 == 0) { r = 196; g = 126; b = 128; }
            if (x % 8 == 0 || y % 8 == 0) { r = 30; g = 46; b = 32; }
        } else if (slot == 1) {
            r = 52 + n / 2; g = 58 + n / 2; b = 48 + n / 3;
            if (y % 16 < 1 || (x + (y / 16) * 8) % 16 < 1) { r = 34; g = 36; b = 30; }
            if (y > 25) { r = 42; g = 62; b = 42; }
            if (h % 23 == 0) { r = 30; g = 48; b = 34; }
        } else if (slot == 2) {
            r = 78 + n / 2; g = 62 + n / 2; b = 58 + n / 2;
            if ((x + y) % 16 == 0) { r = 190; g = 142; b = 96; }
            if (x % 8 == 0 || y % 8 == 0) { r = 42; g = 34; b = 34; }
        } else {
            r = 68 + n / 2; g = 66 + n / 2; b = 60 + n / 2;
            if (x % 8 == 2 && y % 8 == 2) { r = 198; g = 180; b = 128; }
            if (y % 8 == 0) { r = 42; g = 38; b = 38; }
        }
        put(im, x, y, r, g, b);
    }
}

static void tex_deep(int slot, Image *im) {
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        unsigned h = thash(x, y, 109 + slot);
        int n = (int)(h & 15);
        int r, g, b;
        if (slot == 0) {
            r = 24 + n / 3; g = 48 + n / 3; b = 52 + n / 3;
            if (x % 8 == 0 || y % 8 == 0) { r = 12; g = 28; b = 32; }
            if (h % 157 == 0) { r = 96; g = 168; b = 174; }
        } else if (slot == 1) {
            r = 42 + n / 3; g = 52 + n / 3; b = 52 + n / 3;
            if (y % 16 < 1 || x % 16 < 1) { r = 24; g = 36; b = 38; }
            if (h % 71 == 0) { r = 110; g = 64; b = 58; }
            if (x % 16 == 4 && y % 16 == 4) { r = 180; g = 150; b = 96; }
        } else if (slot == 2) {
            int stripe = ((x + y) % 14) < 7;
            r = stripe ? 186 : 32; g = stripe ? 152 : 44; b = stripe ? 82 : 46;
            if (y < 2 || y > 29) { r = 16; g = 28; b = 30; }
        } else {
            r = 28 + n / 3; g = 44 + n / 3; b = 48 + n / 3;
            int dx = x % 16 - 8, dy = y % 16 - 8;
            if (dx * dx + dy * dy < 10) { r = 70; g = 92; b = 94; }
            if (y % 16 == 8) { r = 12; g = 26; b = 30; }
        }
        put(im, x, y, r, g, b);
    }
}

static void tex_sky(int slot, Image *im) {
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        unsigned h = thash(x, y, 149 + slot);
        int n = (int)(h & 15);
        int r, g, b;
        if (slot == 0) {
            r = 58 + n / 2; g = 54 + n / 2; b = 60 + n / 2;
            if (x % 8 == 0 || y % 8 == 0) { r = 46; g = 42; b = 50; }
            if (h % 41 == 0) { r += 10; g += 9; b += 10; }
        } else if (slot == 1) {
            r = 48 + n / 3; g = 44 + n / 3; b = 52 + n / 3;
            int row = y / 8;
            if (y % 8 < 1) { r = 30; g = 28; b = 36; }
            if (x > 5 && x < 12 && y % 8 > 2 && y % 8 < 7) { r = 176; g = 148; b = 84; }
            if (x > 19 && x < 27 && y % 8 > 2 && y % 8 < 7) { r = 98; g = 158; b = 172; }
            if (row % 2) { r += 4; g += 4; b += 6; }
        } else if (slot == 2) {
            r = 50 + n / 3; g = 46 + n / 3; b = 56 + n / 3;
            if (y % 16 > 12) { r = 226; g = 198; b = 96; }
            if ((x + y) % 16 == 0) { r = 190; g = 114; b = 120; }
        } else {
            r = 44 + n / 3; g = 42 + n / 3; b = 50 + n / 3;
            if (y % 6 == 0) { r = 28; g = 26; b = 34; }
            if (x % 10 == 2 && y % 6 == 3) { r = 80; g = 76; b = 86; }
        }
        put(im, x, y, r, g, b);
    }
}

void t3_pack_load(T3Pack *pack, int id) {
    if (pack->ready) return;
    if (id < 0 || id > 4) id = 0;
    for (int i = 0; i < 4; i++) {
        Image im = GenImageColor(32, 32, (Color){ 0, 0, 0, 255 });
        if (id == 0) tex_null(i, &im);
        else if (id == 1) tex_gate(i, &im);
        else if (id == 2) tex_garden(i, &im);
        else if (id == 3) tex_deep(i, &im);
        else tex_sky(i, &im);
        pack->tex[i] = finish(im);
    }
    pack->ready = true;
}

typedef struct { float x, y, z, u, v; } TV;

static void quad(TV a, TV b, TV c, TV d) {
    rlTexCoord2f(a.u, a.v); rlVertex3f(a.x, a.y, a.z);
    rlTexCoord2f(b.u, b.v); rlVertex3f(b.x, b.y, b.z);
    rlTexCoord2f(c.u, c.v); rlVertex3f(c.x, c.y, c.z);
    rlTexCoord2f(d.u, d.v); rlVertex3f(d.x, d.y, d.z);
}

void t3_box(Texture2D tex, float x, float y, float z, float w, float h, float d,
            float uv, Color tint) {
    if (uv <= 0.01f) uv = 1.0f;
    float hw = w * 0.5f, hd = d * 0.5f;
    float ux = w / uv, uz = d / uv, uy = h / uv;
    rlSetTexture(tex.id);
    rlBegin(RL_QUADS);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    // +Z
    quad((TV){ x - hw, y, z + hd, 0, 0 }, (TV){ x + hw, y, z + hd, ux, 0 },
         (TV){ x + hw, y + h, z + hd, ux, uy }, (TV){ x - hw, y + h, z + hd, 0, uy });
    // -Z
    quad((TV){ x + hw, y, z - hd, 0, 0 }, (TV){ x - hw, y, z - hd, ux, 0 },
         (TV){ x - hw, y + h, z - hd, ux, uy }, (TV){ x + hw, y + h, z - hd, 0, uy });
    // +X
    quad((TV){ x + hw, y, z + hd, 0, 0 }, (TV){ x + hw, y, z - hd, uz, 0 },
         (TV){ x + hw, y + h, z - hd, uz, uy }, (TV){ x + hw, y + h, z + hd, 0, uy });
    // -X
    quad((TV){ x - hw, y, z - hd, 0, 0 }, (TV){ x - hw, y, z + hd, uz, 0 },
         (TV){ x - hw, y + h, z + hd, uz, uy }, (TV){ x - hw, y + h, z - hd, 0, uy });
    // top
    quad((TV){ x - hw, y + h, z + hd, 0, 0 }, (TV){ x + hw, y + h, z + hd, ux, 0 },
         (TV){ x + hw, y + h, z - hd, ux, uz }, (TV){ x - hw, y + h, z - hd, 0, uz });
    rlEnd();
    rlSetTexture(0);
}

void t3_floor(Texture2D tex, float x, float z, float w, float d, float uv, Color tint) {
    if (uv <= 0.01f) uv = 1.0f;
    float hw = w * 0.5f, hd = d * 0.5f;
    float u = w / uv, v = d / uv;
    rlSetTexture(tex.id);
    rlBegin(RL_QUADS);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    quad((TV){ x - hw, 0.03f, z - hd, 0, 0 }, (TV){ x + hw, 0.03f, z - hd, u, 0 },
         (TV){ x + hw, 0.03f, z + hd, u, v }, (TV){ x - hw, 0.03f, z + hd, 0, v });
    rlEnd();
    rlSetTexture(0);
}
