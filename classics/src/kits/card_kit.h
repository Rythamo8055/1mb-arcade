#ifndef CLASSICS_CARD_KIT_H
#define CLASSICS_CARD_KIT_H
#include "../core.h"
void card_draw(float x, float y, float w, float h, int id, bool up);
void card_shuffle(int *deck, int n);
void card_sort(int *hand, int n);
Color card_ink(int id);
#endif
