#include "game.h"
#include "save.h"
#include "display.h"
#include <stdio.h>

// -------------- Game Functions ----------
i32 game_init(void){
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
            case SDLK_q:
                state->running = false;
                break;
            case SDLK_w:
                if(state->log_viewer_active){
                    state->log_selected = (state->log_selected - 1 + state->log_count) % state->log_count;
                } else {
                    state->ship_y -= STEP_PIXELS;
                    state->ship_direction = '^';
                }
                break;
            case SDLK_s:
                if(state->log_viewer_active){
                    state->log_selected = (state->log_selected + 1) % state->log_count;
                } else {
                    state->ship_y += STEP_PIXELS;
                    state->ship_direction = 'v';
                }
                break;
            case SDLK_a:
                if(!state->log_viewer_active){
                    state->ship_x -= STEP_PIXELS;
                    state->ship_direction = '<';
                }
                break;
            case SDLK_d:
                if(!state->log_viewer_active){
                    state->ship_x += STEP_PIXELS;
                    state->ship_direction = '>';
                }
                break;
            case SDLK_x:
                if(!state->scan_active){
                    // Start scan
                    find_closest_planets(&state->universe, state->ship_x, state->ship_y, 
                                        state->scan_results, MAX_SCAN_RESULTS, &state->scan_count);
                    state->scan_selected = 0;
                    state->scan_active = true;
                } else {
                    // Cycle through scan results
                    state->scan_selected = (state->scan_selected + 1) % state->scan_count;
                }
                break;
            case SDLK_ESCAPE:
                if(state->scan_active){
                    state->scan_active = false;
                } else if(state->log_viewer_active){
                    state->log_viewer_active = false;
                } else {
                    state->running = false;
                }
                break;
            case SDLK_l:
                if(!state->scan_active && state->log_count > 0){
                    state->log_viewer_active = !state->log_viewer_active;
                    state->log_selected = 0;
                }
                break;
            case SDLK_RETURN:
                if(state->scan_active && state->scan_count > 0){
                    // Set target to selected scan result
                    state->target_planet = state->scan_results[state->scan_selected];
                    state->scan_active = false;
                } else if(state->log_viewer_active && state->log_count > 0){
                    // Set target to selected log entry
                    Planet *found = NULL;
                    u32 target_seed = (u32)state->planet_log[state->log_selected].planet_info.seed;
                    
                    // First check if planet is already in cache
                    for(i32 i=0; i<MAX_CACHED_PLANETS; i++){
                        if(!state->universe.planets[i].in_use) continue;
                        if((u32)state->universe.planets[i].seed == target_seed){
                            found = &state->universe.planets[i];
                            break;
                        }
                    }
                    
                    // If not found in cache, we can still target the logged planet data
                    if(found){
                        state->target_planet = found;
                    } else {
                        // Planet not in cache - use a different approach
                        // For now, we'll use the stored planet info directly
                        // (This is a limitation of the infinite system)
                        printf("Target planet %s not currently loaded\n", state->planet_log[state->log_selected].planet_info.id);
                    }
                    state->log_viewer_active = false;
                }
                break;
            case SDLK_h:
                state->help_on = !state->help_on;
                break;
            case SDLK_r:{
                f32 nd;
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
            case SDLK_3:
            case SDLK_4:
            case SDLK_5:
            case SDLK_6:
            case SDLK_7:
            case SDLK_8:
            case SDLK_9:{
                // Check if we're near a planet for actions
                f32 nd;
                Planet *np = find_nearest_planet(&state->universe, state->ship_x, state->ship_y, &nd);
                
                if(np && nd <= NEAR_RADIUS && (event->key.keysym.sym <= SDLK_3)){
                    // Planet actions (only for keys 1-3)
                    load_deltas(np, &state->tmp_log);
                    if(state->tmp_log.count < MAX_ACTIONS){
                        Action a;
                        if(event->key.keysym.sym == SDLK_1){
                            a.type = ACT_KILL_ANIMAL;
                            a.target_id = (i32)(state->tmp_log.count % 32);
                        }
                        else if(event->key.keysym.sym == SDLK_2){
                            a.type = ACT_ADD_ROCK;
                            a.target_id = (i32)(state->tmp_log.count % 64);
                        }
                        else{
                            a.type = ACT_DIG_HOLE;
                            a.target_id = (i32)(state->tmp_log.count % 128);
                        }
                        state->tmp_log.actions[state->tmp_log.count++] = a;
                        save_deltas(np, &state->tmp_log);
                    }
                } else {
                    // Quick target visited planets (keys 1-9)
                    i32 idx = event->key.keysym.sym - SDLK_1; // 0-8
                    if(idx < state->visited_count){
                        state->target_planet = state->visited[idx];
                    }
                }
                break;
            }
        }
    }
}

void add_visited_planet(GameState *state, Planet *planet){
    // Check if already visited
    for(i32 i=0; i<state->visited_count; i++){
        if(state->visited[i] == planet) return;
    }
    
    // Add to visited list if space available
    if(state->visited_count < MAX_VISITED){
        state->visited[state->visited_count++] = planet;
    }
}

bool is_planet_visited(GameState *state, Planet *planet){
    for(i32 i=0; i<state->visited_count; i++){
        if(state->visited[i] == planet) return true;
    }
    return false;
}

PlanetLogEntry* find_log_entry(GameState *state, Planet *planet){
    for(i32 i=0; i<state->log_count; i++){
        if((u32)state->planet_log[i].planet_info.seed == (u32)planet->seed) {
            return &state->planet_log[i];
        }
    }
    return NULL;
}

void add_to_planet_log(GameState *state, Planet *planet){
    PlanetLogEntry *entry = find_log_entry(state, planet);
    
    if(entry) {
        // Planet already in log, increment visit count
        entry->visit_count++;
        // Update planet info in case it changed
        entry->planet_info = *planet;
        // Save to disk
        save_planet_log(entry);
    } else if(state->log_count < MAX_LOG_ENTRIES) {
        // Add new entry
        entry = &state->planet_log[state->log_count++];
        entry->planet_info = *planet;
        entry->visit_count = 1;
        entry->has_snapshot = false;
        
        // Clear snapshot
        for(i32 y=0; y<PLANET_SNAPSHOT_SIZE; y++){
            for(i32 x=0; x<PLANET_SNAPSHOT_SIZE; x++){
                entry->visual[y][x].ch = ' ';
                entry->visual[y][x].r = 0;
                entry->visual[y][x].g = 0;
                entry->visual[y][x].b = 0;
            }
        }
        
        // Save to disk
        save_planet_log(entry);
    } else {
        // Memory log is full, try to load existing entry from disk or add as disk-only
        PlanetLogEntry disk_entry;
        if(load_planet_log((u32)planet->seed, &disk_entry)) {
            // Found on disk, update visit count
            disk_entry.visit_count++;
            disk_entry.planet_info = *planet;
            save_planet_log(&disk_entry);
        } else {
            // New planet, create disk-only entry
            disk_entry.planet_info = *planet;
            disk_entry.visit_count = 1;
            disk_entry.has_snapshot = false;
            
            // Clear snapshot
            for(i32 y=0; y<PLANET_SNAPSHOT_SIZE; y++){
                for(i32 x=0; x<PLANET_SNAPSHOT_SIZE; x++){
                    disk_entry.visual[y][x].ch = ' ';
                    disk_entry.visual[y][x].r = 0;
                    disk_entry.visual[y][x].g = 0;
                    disk_entry.visual[y][x].b = 0;
                }
            }
            
            save_planet_log(&disk_entry);
        }
    }
}

void capture_planet_snapshot(GameState *state, Planet *planet){
    PlanetLogEntry *entry = find_log_entry(state, planet);
    if(entry) {
        // Capture visual snapshot for memory entry
        capture_planet_visual(planet, entry->visual);
        entry->has_snapshot = true;
        // Save to disk
        save_planet_log(entry);
    } else {
        // Not in memory, load from disk, update, and save back
        PlanetLogEntry disk_entry;
        if(load_planet_log((u32)planet->seed, &disk_entry)) {
            capture_planet_visual(planet, disk_entry.visual);
            disk_entry.has_snapshot = true;
            disk_entry.planet_info = *planet; // Update planet info too
            save_planet_log(&disk_entry);
        }
    }
}

void game_update(GameState *state){
    // Check if near a planet and mark as visited
    f32 dist;
    Planet *near = find_nearest_planet(&state->universe, state->ship_x, state->ship_y, &dist);
    if(near && dist <= NEAR_RADIUS){
        add_visited_planet(state, near);
        add_to_planet_log(state, near);
        capture_planet_snapshot(state, near);
    }
}

void game_render(GameState *state, SDL_Renderer *renderer, TTF_Font *font){
    render_scene(&state->universe, state->ship_x, state->ship_y, state->ship_direction);
    render_hud(state);
    render_to_sdl(renderer, font);
}
