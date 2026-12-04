#ifndef CLASSICS_CORE_H
#define CLASSICS_CORE_H

#include <stdbool.h>
#include <stdint.h>
#include "raylib.h"
#include "audio.h"

#define SCREEN_W 480
#define SCREEN_H 270

typedef struct {
    bool left, right, up, down;
    bool left_pressed, right_pressed, up_pressed, down_pressed;
    bool action;       // space pressed
    bool action_down;  // space held
    bool confirm;      // enter
    bool rotate_cw;    // up / x
    bool rotate_ccw;   // z
    bool hold;         // c
    bool restart;      // r
    bool back;         // escape
    bool one, two, three, four, five, six, seven, eight, nine, zero;
    bool h_key, s_key, d_key, p_key;
    bool mute, vol_up, vol_down;
    bool toggle_2p;
    float mouse_x;
    bool mouse_down, mouse_moved;
    bool mouse_left, mouse_right;
    float mouse_gx, mouse_gy;
} Input;

typedef struct {
    const char *title;
    const char *subtitle;
    void (*init)(void);
    void (*update)(Input in, float dt);
    void (*draw)(void);
    const char *(*hud)(void);
    const char *controls;
    int vw, vh; // 0,0 = SCREEN_W x SCREEN_H
} Game;

extern Color C_BG, C_PANEL, C_TEXT, C_DIM, C_ACCENT, C_ACCENT2, C_DANGER, C_GREEN, C_BLUE;

// Pastel pixel-art palette shared by the cabinet UI and the games.
extern Color P_CREAM, P_CREAM2, P_PLUM, P_PLUM2, P_PEACH, P_MINT;
extern Color P_LAVENDER, P_BUTTER, P_SKY, P_ROSE, P_SAGE;

void core_init(void);
Input core_input(void);
Input core_p2_input(void);
bool core_two_player(void);
void core_toggle_two_player(void);
float core_dt(void);
unsigned core_rnd(void);
void core_seed(unsigned s);
float core_clamp(float v, float a, float b);

void c_rect(float x, float y, float w, float h, Color c);
void c_rect_lines(float x, float y, float w, float h, float t, Color c);
void c_circle(float x, float y, float r, Color c);
void c_line(float x0, float y0, float x1, float y1, Color c);
void c_text(const char *s, float x, float y, int size, Color c);
void c_text_center(const char *s, float cx, float y, int size, Color c);
void c_text_scale(const char *s, float x, float y, int scale, Color c);
void c_text_center_scale(const char *s, float cx, float y, int scale, Color c);
int c_text_width(const char *s, int scale);
void c_bar(float x, float y, float w, float h, float v, Color fg, Color bg);
void c_shake(float amount);
void c_shake_update(float dt);
float c_shake_x(void);
float c_shake_y(void);
void c_panel(float x, float y, float w, float h);
void c_scanlines(void);
void c_sfx(int id);

extern const Game GAME_PADDLE;
extern const Game GAME_SNAKE;
extern const Game GAME_BLOCKDROP;
extern const Game GAME_SKYDRIFT;
extern const Game GAME_BRICK;
extern const Game GAME_MERGE;
extern const Game GAME_MINE;
extern const Game GAME_BLACKJACK;
extern const Game GAME_ROCK;
extern const Game GAME_INVADERS;
extern const Game GAME_HOPPER;
extern const Game GAME_GEM;
extern const Game GAME_LIGHTS;
extern const Game GAME_SIMON;
extern const Game GAME_SOKOBAN;
extern const Game GAME_JUMP;
extern const Game GAME_STAR;
extern const Game GAME_DIG;
extern const Game GAME_RACER;
extern const Game GAME_SUDOKU;
extern const Game GAME_TOWER;
extern const Game GAME_CHECKERS;
extern const Game GAME_REVERSI;
extern const Game GAME_CONNECT;
extern const Game GAME_SEA;
extern const Game GAME_MINEXL;
extern const Game GAME_DICE;
extern const Game GAME_WORD;
extern const Game GAME_NONOGRAM;
extern const Game GAME_HEARTS;
extern const Game GAME_PYRAMID;
extern const Game GAME_FISH;
extern const Game GAME_STACK;
extern const Game GAME_BOUNCE;
extern const Game GAME_BOOM;
extern const Game GAME_RHYTHM;
extern const Game GAME_DUNGEON;
extern const Game GAME_CAFE;
extern const Game GAME_GARDEN;
extern const Game GAME_ONEDUNGEON;
extern const Game GAME_LIFT;
extern const Game GAME_TICTACTOE;
extern const Game GAME_MEMORY;
extern const Game GAME_DOTS;
extern const Game GAME_SNAKES;
extern const Game GAME_MANCALA;
extern const Game GAME_GOFISH;
extern const Game GAME_OLDMAID;
extern const Game GAME_DOMINO;
extern const Game GAME_MORRIS;
extern const Game GAME_HELLBYTE;
extern const Game GAME_BYTECITY;
extern const Game GAME_LUM;
extern const Game GAME_BORROW;
extern const Game GAME_MUGSHOT;
extern const Game GAME_NULLSECTOR;
extern const Game GAME_GRAVITYRUN;
extern const Game GAME_IRONBLOOM;
extern const Game GAME_DEEPSIX;
extern const Game GAME_SKYLINE;
extern const Game GAME_ASHFALL;
extern const Game GAME_TIDEBREAK;
extern const Game GAME_STATICSAINT;
extern const Game GAME_GLASSWARDEN;
extern const Game GAME_LASTLAMP;
extern const Game GAME_MOSSKNIGHT;
extern const Game GAME_TINCOURIER;
extern const Game GAME_DUNETOW;
extern const Game GAME_CROWNRUST;
extern const Game GAME_ORCHARD9;
extern const Game GAME_ROOM404;
extern const Game GAME_SALTMACHINE;
extern const Game GAME_LIGHTWELL;
extern const Game GAME_DEEPARCHIVE;
extern const Game GAME_TINYGIANT;
extern const Game GAME_DUSTRUN;
extern const Game GAME_HULLDIVER;
extern const Game GAME_MAGLEV;
extern const Game GAME_ORBITSCOOP;
extern const Game GAME_TOWERLIFT;
extern const Game GAME_NIGHTSHIFT3D;
extern const Game GAME_HOLLOWFLOOR;
extern const Game GAME_SIGNALLOST;
extern const Game GAME_TENANT;
extern const Game GAME_COLDROOM;
extern const Game GAME_ZEROGFOOTBALL;
extern const Game GAME_DRONEDERBY;
extern const Game GAME_SPLASHCOURT;
extern const Game GAME_RINGTOSS;
extern const Game GAME_BOWLING3D;
extern const Game GAME_ANTENNA;
extern const Game GAME_SWARM_GARDEN;
extern const Game GAME_BRIDGE_BUILDER;
extern const Game GAME_SIGNAL_TOWER;
extern const Game GAME_FOUNDRY;
extern const Game GAME_MOTHMUSEUM;
extern const Game GAME_PAPERMOON;
extern const Game GAME_TAPELOOP;
extern const Game GAME_SMALLGOD;
extern const Game GAME_LASTWINDOW;


#endif
