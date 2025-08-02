#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "planet.h"

// -------------- Game State --------------
typedef struct {
    Universe universe;
    float ship_x, ship_y;
    char ship_direction;
    int scan_index;
    bool help_on;
    bool running;
    DeltaLog tmp_log;
} GameState;

// -------------- Game Functions ----------
int game_init(void);
void game_cleanup(void);
TTF_Font* load_font(void);
void handle_input(SDL_Event *event, GameState *state);
void game_update(GameState *state);
void game_render(GameState *state, SDL_Renderer *renderer, TTF_Font *font);

#endif
