#include "game.h"
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

i32 main(i32 argc, char **argv){
    srand((u32)time(NULL));
    
    // Parse command line arguments
    u64 universe_seed = rand64();
    if(argc>=3 && strcmp(argv[1],"--universe")==0){
        u64 tmp=0;
        if(sscanf(argv[2],"%llx",&tmp)==1 || sscanf(argv[2],"0x%llx",&tmp)==1){
            universe_seed=(u64)tmp;
        }
    }
    
    // Initialize game systems
    if(game_init() < 0){
        return 1;
    }
    
    // Create window and renderer
    SDL_Window *window = SDL_CreateWindow("Planet Explorer",
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          WINDOW_WIDTH, WINDOW_HEIGHT,
                                          SDL_WINDOW_SHOWN);
    if(!window){
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        game_cleanup();
        return 1;
    }
    
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if(!renderer){
        fprintf(stderr, "Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        game_cleanup();
        return 1;
    }
    
    // Load font
    TTF_Font *font = load_font();
    if(!font){
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        game_cleanup();
        return 1;
    }
    
    // Initialize game state
    GameState state = {0};
    gen_universe(universe_seed, &state.universe);
    
    // Start at origin and generate initial planets
    state.ship_x = 0.0f;
    state.ship_y = 0.0f;
    update_universe(&state.universe, state.ship_x, state.ship_y);
    
    // Find nearest planet and start near it
    f32 dist;
    Planet *nearest = find_nearest_planet(&state.universe, state.ship_x, state.ship_y, &dist);
    if(nearest) {
        state.ship_x = nearest->x + 50.0f;  // Start 50 units away from planet
        state.ship_y = nearest->y;
    }
    state.ship_direction = '^';
    state.help_on = true;
    state.running = true;
    state.tmp_log.count = 0;
    
    // Initialize scan and target system
    state.scan_active = false;
    state.scan_count = 0;
    state.scan_selected = 0;
    state.target_planet = NULL;
    state.visited_count = 0;
    
    // Initialize planet log system
    state.log_count = 0;
    state.log_viewer_active = false;
    state.log_selected = 0;
    
    ensure_save_dir();
    
    printf("Planet Explorer - Universe seed: 0x%016llX\n", (u64)universe_seed);
    
    // Main game loop
    SDL_Event event;
    while(state.running){
        // Handle events
        while(SDL_PollEvent(&event)){
            handle_input(&event, &state);
        }
        
        // Update universe (generate planets around player)
        update_universe(&state.universe, state.ship_x, state.ship_y);
        
        // Update game state
        game_update(&state);
        
        // Render
        game_render(&state, renderer, font);
        
        SDL_Delay(33); // ~30 FPS
    }
    
    // Cleanup
    TTF_CloseFont(font);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    game_cleanup();
    
    return 0;
}
