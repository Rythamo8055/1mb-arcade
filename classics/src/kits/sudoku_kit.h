#ifndef CLASSICS_SUDOKU_KIT_H
#define CLASSICS_SUDOKU_KIT_H
#include "../core.h"
void sudoku_kit_init(void);
void sudoku_kit_update(Input in, float dt);
void sudoku_kit_draw(void);
const char *sudoku_kit_hud(void);
#endif
