#ifndef CLASSICS_AUDIO_H
#define CLASSICS_AUDIO_H

#include <stdbool.h>

typedef enum {
    SFX_SELECT = 0,
    SFX_CONFIRM,
    SFX_HIT,
    SFX_SCORE,
    SFX_GAME_OVER,
    SFX_START,
    SFX_COIN,
    SFX_ERROR,
    SFX_LEVEL,
    SFX_TICK,
    SFX_LOCK,
    SFX_MOVE,
    SFX_COUNT
} Sfx;

void a_init(void);
void a_shutdown(void);
void a_play(int id);
void a_toggle_mute(void);
void a_volume_up(void);
void a_volume_down(void);
bool a_muted(void);
bool a_ready(void);
int a_volume_percent(void);

#endif
