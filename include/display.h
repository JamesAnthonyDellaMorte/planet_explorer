#ifndef DISPLAY_H
#define DISPLAY_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "common.h"
#include "planet.h"

// Colors (RGB)
#define COLOR_BLACK     {0, 0, 0}
#define COLOR_WHITE     {255, 255, 255}
#define COLOR_GREEN     {0, 255, 0}
#define COLOR_YELLOW    {255, 255, 0}
#define COLOR_RED       {255, 0, 0}
#define COLOR_CYAN      {0, 255, 255}
#define COLOR_BLUE      {0, 0, 255}
#define COLOR_GRAY      {128, 128, 128}

typedef struct {
    uint8_t r, g, b;
} Color;

typedef struct {
    char ch;
    Color fg;
    Color bg;
} Cell;

// Global display buffer
extern Cell display[SCREEN_ROWS][SCREEN_COLS];

// -------------- Display Functions -------
void clear_display(void);
void draw_char_color(int x, int y, char ch, Color fg);
void draw_string(int x, int y, const char *str, Color fg);
void draw_char(int x, int y, char ch);

// -------------- Rendering ---------------
void draw_circle_color(int cx, int cy, int radius, char ch, Color col);
void render_planet_at(const Planet *p, int px, int py);
void render_scene(Universe *u, float sx, float sy, char ship_dir);
void render_hud(void *state);
void render_to_sdl(SDL_Renderer *renderer, TTF_Font *font);
void capture_planet_visual(const Planet *p, void *snapshot_cells);

#endif
