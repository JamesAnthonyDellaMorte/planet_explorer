#include "game.h"
#include "save.h"
#include "display.h"
#include <stdio.h>

// -------------- Game Functions ----------
int game_init(void){
    // Initialize SDL
    if(SDL_Init(SDL_INIT_VIDEO) < 0){
        fprintf(stderr, "SDL init failed: %s\n", SDL_GetError());
        return -1;
    }
    
    // Initialize SDL_ttf
    if(TTF_Init() < 0){
        fprintf(stderr, "TTF init failed: %s\n", TTF_GetError());
        SDL_Quit();
        return -1;
    }
    
    return 0;
}

void game_cleanup(void){
    TTF_Quit();
    SDL_Quit();
}

TTF_Font* load_font(void){
    // Load font
    TTF_Font *font = TTF_OpenFont("/System/Library/Fonts/SFNSMono.ttf", 16);
    if(!font){
        // Try alternative paths
        font = TTF_OpenFont("/System/Library/Fonts/Courier.ttc", 16);
        if(!font){
            font = TTF_OpenFont("/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf", 16);
            if(!font){
                fprintf(stderr, "Failed to load font: %s\n", TTF_GetError());
                return NULL;
            }
        }
    }
    return font;
}

void handle_input(SDL_Event *event, GameState *state){
    if(event->type == SDL_QUIT){
        state->running = false;
    }
    else if(event->type == SDL_KEYDOWN){
        switch(event->key.keysym.sym){
            case SDLK_ESCAPE:
            case SDLK_q:
                state->running = false;
                break;
            case SDLK_w:
                state->ship_y -= STEP_PIXELS;
                state->ship_direction = '^';
                break;
            case SDLK_s:
                state->ship_y += STEP_PIXELS;
                state->ship_direction = 'v';
                break;
            case SDLK_a:
                state->ship_x -= STEP_PIXELS;
                state->ship_direction = '<';
                break;
            case SDLK_d:
                state->ship_x += STEP_PIXELS;
                state->ship_direction = '>';
                break;
            case SDLK_x:
                state->scan_index = (state->scan_index + 1) % state->universe.count;
                break;
            case SDLK_h:
                state->help_on = !state->help_on;
                break;
            case SDLK_r:{
                float nd;
                Planet *np = find_nearest_planet(&state->universe, state->ship_x, state->ship_y, &nd);
                if(np && nd < NEAR_RADIUS*3){
                    Planet regen;
                    gen_planet_from_seed(np->seed, &regen);
                    load_deltas(&regen, &state->tmp_log);
                    save_deltas(&regen, &state->tmp_log);
                }
                break;
            }
            case SDLK_1:
            case SDLK_2:
            case SDLK_3:{
                float nd;
                Planet *np = find_nearest_planet(&state->universe, state->ship_x, state->ship_y, &nd);
                if(np && nd <= NEAR_RADIUS){
                    load_deltas(np, &state->tmp_log);
                    if(state->tmp_log.count < MAX_ACTIONS){
                        Action a;
                        if(event->key.keysym.sym == SDLK_1){
                            a.type = ACT_KILL_ANIMAL;
                            a.target_id = (int)(state->tmp_log.count % 32);
                        }
                        else if(event->key.keysym.sym == SDLK_2){
                            a.type = ACT_ADD_ROCK;
                            a.target_id = (int)(state->tmp_log.count % 64);
                        }
                        else{
                            a.type = ACT_DIG_HOLE;
                            a.target_id = (int)(state->tmp_log.count % 128);
                        }
                        state->tmp_log.actions[state->tmp_log.count++] = a;
                        save_deltas(np, &state->tmp_log);
                    }
                }
                break;
            }
        }
    }
}

void game_update(GameState *state){
    // Game logic updates go here
    (void)state; // Currently no frame-based updates needed
}

void game_render(GameState *state, SDL_Renderer *renderer, TTF_Font *font){
    render_scene(&state->universe, state->ship_x, state->ship_y, state->ship_direction);
    render_hud(&state->universe, state->ship_x, state->ship_y, state->scan_index);
    render_to_sdl(renderer, font);
}
