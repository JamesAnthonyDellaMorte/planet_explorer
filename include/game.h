#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "planet.h"

#define MAX_VISITED 32
#define MAX_SCAN_RESULTS 5
#define MAX_LOG_ENTRIES 32
#define PLANET_SNAPSHOT_SIZE 17  // 17x17 grid for planet visual

// -------------- Planet Log System ------
typedef struct {
    char ch;
    uint8_t r, g, b;  // Color components
} SnapshotCell;

typedef struct {
    Planet planet_info;        // Copy of planet data
    SnapshotCell visual[PLANET_SNAPSHOT_SIZE][PLANET_SNAPSHOT_SIZE];  // Visual snapshot
    int visit_count;           // How many times visited
    bool has_snapshot;         // Whether snapshot was captured
} PlanetLogEntry;

// -------------- Game State --------------
typedef struct {
    Universe universe;
    float ship_x, ship_y;
    char ship_direction;
    bool help_on;
    bool running;
    DeltaLog tmp_log;
    
    // Scan system
    bool scan_active;
    Planet* scan_results[MAX_SCAN_RESULTS];
    int scan_count;
    int scan_selected;
    
    // Target system
    Planet* target_planet;
    
    // Visited planets
    Planet* visited[MAX_VISITED];
    int visited_count;
    
    // Planet log system
    PlanetLogEntry planet_log[MAX_LOG_ENTRIES];
    int log_count;
    bool log_viewer_active;
    int log_selected;
} GameState;

// -------------- Game Functions ----------
int game_init(void);
void game_cleanup(void);
TTF_Font* load_font(void);
void handle_input(SDL_Event *event, GameState *state);
void game_update(GameState *state);
void game_render(GameState *state, SDL_Renderer *renderer, TTF_Font *font);
void add_visited_planet(GameState *state, Planet *planet);
bool is_planet_visited(GameState *state, Planet *planet);
void capture_planet_snapshot(GameState *state, Planet *planet);
PlanetLogEntry* find_log_entry(GameState *state, Planet *planet);
void add_to_planet_log(GameState *state, Planet *planet);

#endif
