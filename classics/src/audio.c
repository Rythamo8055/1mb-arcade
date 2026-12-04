#include "audio.h"
#include "raylib.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// A tiny shared procedural sound bank. No audio files: every effect is
// generated from oscillators and noise at startup, then reused by all games.

#define SR 44100

typedef struct {
    short *s;
    int n;
    int cap;
} Buf;

static Sound sfx[SFX_COUNT];
static bool ready;
static bool muted;
static float volume = 0.7f;
static double last_play[SFX_COUNT];

static unsigned rng = 0x9e3779b9u;

static float noise(void) {
    rng = rng * 1664525u + 1013904223u;
    return ((float)((rng >> 8) & 0xffffu) / 32768.0f) - 1.0f;
}

static void buf_reserve(Buf *b, int extra) {
    int need = b->n + extra;
    if (need <= b->cap) return;
    int cap = b->cap ? b->cap : SR;
    while (cap < need) cap *= 2;
    b->s = (short *)realloc(b->s, (size_t)cap * sizeof(short));
    b->cap = cap;
}

static void buf_tone(Buf *b, float f0, float f1, float dur, float vol,
                     int wave, float attack, float release) {
    int n = (int)(dur * SR);
    if (n < 1) return;
    buf_reserve(b, n);
    short *out = b->s + b->n;
    float phase = 0.0f;

    for (int i = 0; i < n; i++) {
        float t = (float)i / (float)SR;
        float k = t / dur;
        float f = f0 + (f1 - f0) * k;
        phase += 6.2831853f * f / (float)SR;

        float v;
        switch (wave) {
        case 0: v = sinf(phase); break;                                  // sine
        case 1: { float ph = phase / 6.2831853f; float saw = ph - floorf(ph + 0.5f); v = 2.0f * fabsf(2.0f * saw) - 1.0f; } break; // triangle
        case 2: v = (sinf(phase) >= 0.0f) ? 0.72f : -0.72f; v += 0.28f * sinf(phase); break; // soft square
        case 3: v = noise(); break;                                      // noise
        default: v = 2.0f * (phase / 6.2831853f - floorf(phase / 6.2831853f + 0.5f)); break; // saw
        }

        float atk = attack > 0.0f ? fminf(1.0f, t / attack) : 1.0f;
        float rel = release > 0.0f ? fminf(1.0f, (dur - t) / release) : 1.0f;
        float env = atk * rel * (1.0f - 0.22f * k);
        float s = v * vol * env;
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        out[i] = (short)(s * 32767.0f);
    }
    b->n += n;
}

static void buf_noise_hit(Buf *b, float dur, float vol) {
    int n = (int)(dur * SR);
    if (n < 1) return;
    buf_reserve(b, n);
    short *out = b->s + b->n;
    float lp = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = (float)i / (float)SR;
        float k = t / dur;
        lp += 0.18f * (noise() - lp);
        float env = (1.0f - k) * (1.0f - k);
        float s = (lp * 0.8f + sinf(6.2831853f * (160.0f - 80.0f * k) * t) * 0.25f) * vol * env;
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        out[i] = (short)(s * 32767.0f);
    }
    b->n += n;
}

static Sound make_sound(Buf *b) {
    Wave w = { 0 };
    w.frameCount = (unsigned int)b->n;
    w.sampleRate = SR;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = b->s;
    Sound s = LoadSoundFromWave(w);
    free(b->s);
    b->s = NULL;
    b->n = b->cap = 0;
    return s;
}

static void build_sounds(void) {
    Buf b = { 0 };

    // 0: menu move
    b.n = b.cap = 0;
    buf_tone(&b, 880.0f, 880.0f, 0.045f, 0.22f, 2, 0.002f, 0.025f);
    sfx[SFX_SELECT] = make_sound(&b);

    // 1: confirm
    b.n = b.cap = 0;
    buf_tone(&b, 660.0f, 660.0f, 0.055f, 0.24f, 1, 0.003f, 0.035f);
    buf_tone(&b, 990.0f, 990.0f, 0.090f, 0.24f, 1, 0.003f, 0.060f);
    sfx[SFX_CONFIRM] = make_sound(&b);

    // 2: paddle / impact
    b.n = b.cap = 0;
    buf_noise_hit(&b, 0.075f, 0.34f);
    sfx[SFX_HIT] = make_sound(&b);

    // 3: score / line clear
    b.n = b.cap = 0;
    buf_tone(&b, 880.0f, 880.0f, 0.040f, 0.22f, 1, 0.002f, 0.025f);
    buf_tone(&b, 1100.0f, 1100.0f, 0.040f, 0.22f, 1, 0.002f, 0.025f);
    buf_tone(&b, 1320.0f, 1320.0f, 0.095f, 0.22f, 1, 0.002f, 0.070f);
    sfx[SFX_SCORE] = make_sound(&b);

    // 4: game over
    b.n = b.cap = 0;
    buf_tone(&b, 392.0f, 392.0f, 0.120f, 0.24f, 1, 0.004f, 0.080f);
    buf_tone(&b, 330.0f, 330.0f, 0.120f, 0.24f, 1, 0.004f, 0.080f);
    buf_tone(&b, 262.0f, 220.0f, 0.300f, 0.25f, 1, 0.004f, 0.200f);
    sfx[SFX_GAME_OVER] = make_sound(&b);

    // 5: start
    b.n = b.cap = 0;
    buf_tone(&b, 523.0f, 523.0f, 0.060f, 0.22f, 1, 0.002f, 0.040f);
    buf_tone(&b, 659.0f, 659.0f, 0.060f, 0.22f, 1, 0.002f, 0.040f);
    buf_tone(&b, 784.0f, 784.0f, 0.060f, 0.22f, 1, 0.002f, 0.040f);
    buf_tone(&b, 1047.0f, 1047.0f, 0.110f, 0.22f, 1, 0.002f, 0.080f);
    sfx[SFX_START] = make_sound(&b);

    // 6: coin / food
    b.n = b.cap = 0;
    buf_tone(&b, 988.0f, 988.0f, 0.045f, 0.24f, 1, 0.002f, 0.030f);
    buf_tone(&b, 1319.0f, 1319.0f, 0.100f, 0.24f, 1, 0.002f, 0.070f);
    sfx[SFX_COIN] = make_sound(&b);

    // 7: error
    b.n = b.cap = 0;
    buf_tone(&b, 130.0f, 110.0f, 0.150f, 0.25f, 2, 0.004f, 0.100f);
    sfx[SFX_ERROR] = make_sound(&b);

    // 8: level up
    b.n = b.cap = 0;
    buf_tone(&b, 523.0f, 523.0f, 0.050f, 0.22f, 1, 0.002f, 0.030f);
    buf_tone(&b, 659.0f, 659.0f, 0.050f, 0.22f, 1, 0.002f, 0.030f);
    buf_tone(&b, 784.0f, 784.0f, 0.050f, 0.22f, 1, 0.002f, 0.030f);
    buf_tone(&b, 1047.0f, 1047.0f, 0.120f, 0.22f, 1, 0.002f, 0.080f);
    sfx[SFX_LEVEL] = make_sound(&b);

    // 9: tick / rotate
    b.n = b.cap = 0;
    buf_tone(&b, 1200.0f, 1200.0f, 0.022f, 0.16f, 2, 0.001f, 0.015f);
    sfx[SFX_TICK] = make_sound(&b);

    // 10: lock / thud
    b.n = b.cap = 0;
    buf_tone(&b, 120.0f, 80.0f, 0.080f, 0.30f, 0, 0.002f, 0.060f);
    buf_noise_hit(&b, 0.035f, 0.14f);
    sfx[SFX_LOCK] = make_sound(&b);

    // 11: soft move
    b.n = b.cap = 0;
    buf_tone(&b, 440.0f, 440.0f, 0.030f, 0.12f, 1, 0.002f, 0.020f);
    sfx[SFX_MOVE] = make_sound(&b);
}

void a_init(void) {
    if (ready) return;
    InitAudioDevice();
    ready = IsAudioDeviceReady();
    if (!ready) return;
    SetMasterVolume(volume);
    build_sounds();
}

void a_shutdown(void) {
    if (!ready) return;
    for (int i = 0; i < SFX_COUNT; i++) UnloadSound(sfx[i]);
    CloseAudioDevice();
    ready = false;
}

void a_play(int id) {
    if (!ready || muted || id < 0 || id >= SFX_COUNT) return;
    static const float cooldown[SFX_COUNT] = {
        0.025f, 0.03f, 0.035f, 0.03f, 0.20f, 0.15f,
        0.03f, 0.10f, 0.10f, 0.018f, 0.04f, 0.025f
    };
    double now = GetTime();
    if (now - last_play[id] < (double)cooldown[id]) return;
    last_play[id] = now;
    PlaySound(sfx[id]);
}

void a_toggle_mute(void) {
    muted = !muted;
    if (ready) SetMasterVolume(muted ? 0.0f : volume);
}

void a_volume_up(void) {
    volume += 0.1f;
    if (volume > 1.0f) volume = 1.0f;
    if (ready && !muted) SetMasterVolume(volume);
}

void a_volume_down(void) {
    volume -= 0.1f;
    if (volume < 0.0f) volume = 0.0f;
    if (ready && !muted) SetMasterVolume(volume);
}

bool a_muted(void) { return muted; }
bool a_ready(void) { return ready; }
int a_volume_percent(void) { return (int)(volume * 100.0f + 0.5f); }
