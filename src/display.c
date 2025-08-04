#include "display.h"
#include "game.h"
#include "save.h"
#include "common.h"
#include <string.h>
#include <math.h>

// Global display buffer
Cell display[SCREEN_ROWS][SCREEN_COLS];

// -------------- Display Functions -------
void clear_display(void){
    Color black = COLOR_BLACK;
    for(i32 y=0; y<SCREEN_ROWS; y++){
        for(i32 x=0; x<SCREEN_COLS; x++){
            display[y][x].ch = ' ';
            display[y][x].fg = (Color)COLOR_WHITE;
            display[y][x].bg = black;
        }
    }
}

void draw_char_color(i32 x, i32 y, char ch, Color fg){
    if(x>=0 && y>=0 && x<SCREEN_COLS && y<SCREEN_ROWS){
        display[y][x].ch = ch;
        display[y][x].fg = fg;
    }
}

void draw_string(i32 x, i32 y, const char *str, Color fg){
    for(i32 i=0; str[i] && x+i<SCREEN_COLS; i++){
        draw_char_color(x+i, y, str[i], fg);
    }
}

void draw_char(i32 x, i32 y, char ch){
    draw_char_color(x, y, ch, (Color)COLOR_WHITE);
}

// -------------- Rendering --------------
void draw_circle_color(i32 cx, i32 cy, i32 radius, char ch, Color col){
    for(i32 y=-radius; y<=radius; y++){
        for(i32 x=-radius; x<=radius; x++){
            f32 dist = sqrtf(x*x + y*y);
            if(dist >= radius-0.5f && dist <= radius+0.5f){
                draw_char_color(cx+x, cy+y, ch, col);
            }
        }
    }
}

void render_planet_at(const Planet *p, i32 px, i32 py){
    i32 radius = 8;
    
    // Get biome colors
    Color outer_col, middle_col, inner_col;
    char outer_char, middle_char, inner_char, fill_char;
    
    if(strcmp(p->biome, "Lush") == 0){
        outer_col = (Color)COLOR_GREEN;
        middle_col = (Color)COLOR_GREEN;
        inner_col = (Color)COLOR_YELLOW;
        outer_char = '#'; middle_char = '*'; inner_char = 'w'; fill_char = '.';
    } else if(strcmp(p->biome, "Desert") == 0){
        outer_col = (Color)COLOR_YELLOW;
        middle_col = (Color)COLOR_YELLOW;
        inner_col = (Color)COLOR_YELLOW;
        outer_char = '~'; middle_char = '='; inner_char = '-'; fill_char = '.';
    } else if(strcmp(p->biome, "Frozen") == 0){
        outer_col = (Color)COLOR_CYAN;
        middle_col = (Color)COLOR_CYAN;
        inner_col = (Color)COLOR_WHITE;
        outer_char = '*'; middle_char = '+'; inner_char = 'x'; fill_char = '.';
    } else if(strcmp(p->biome, "Toxic") == 0){
        outer_col = (Color)COLOR_GREEN;
        middle_col = (Color)COLOR_YELLOW;
        inner_col = (Color)COLOR_RED;
        outer_char = '&'; middle_char = '%'; inner_char = '!'; fill_char = '~';
    } else if(strcmp(p->biome, "Volcanic") == 0){
        outer_col = (Color)COLOR_RED;
        middle_col = (Color)COLOR_YELLOW;
        inner_col = (Color)COLOR_RED;
        outer_char = 'M'; middle_char = 'A'; inner_char = '^'; fill_char = 'v';
    } else {
        outer_col = (Color)COLOR_BLUE;
        middle_col = (Color)COLOR_CYAN;
        inner_col = (Color)COLOR_BLUE;
        outer_char = '~'; middle_char = 'o'; inner_char = '~'; fill_char = '.';
    }
    
    // Draw planet
    draw_circle_color(px, py, radius, outer_char, outer_col);
    draw_circle_color(px, py, radius-1, middle_char, middle_col);
    draw_circle_color(px, py, radius-2, inner_char, inner_col);
    
    // Fill interior
    for(i32 y=-radius+3; y<=radius-3; y++){
        for(i32 x=-radius+3; x<=radius-3; x++){
            if(x*x + y*y < (radius-3)*(radius-3)){
                if((x+y) % 3 == 0 && fill_char != '.'){
                    draw_char_color(px+x, py+y, fill_char, inner_col);
                } else {
                    draw_char_color(px+x, py+y, '.', (Color)COLOR_GRAY);
                }
            }
        }
    }
    
    // Planet ID (centered)
    i32 id_len = strlen(p->id);
    draw_string(px - id_len/2, py, p->id, (Color)COLOR_WHITE);
}

void render_scene(Universe *u, f32 sx, f32 sy, char ship_dir){
    clear_display();
    
    // View centered on ship
    f32 cx = sx - SCREEN_COLS/2.0f;
    f32 cy = sy - SCREEN_ROWS/2.0f;
    
    // Starfield
    for(i32 i=0; i<100; i++){
        u64 s = fnv1a64(&u->universe_seed,sizeof(u->universe_seed)) ^ i;
        i32 x = (i32)(s % SCREEN_COLS);
        i32 y = (i32)((s>>16) % SCREEN_ROWS);
        draw_char(x, y, '.');
    }
    
    // Planets
    for(i32 i=0; i<MAX_CACHED_PLANETS; i++){
        if(!u->planets[i].in_use) continue;
        i32 px = (i32)roundf((u->planets[i].x - cx));
        i32 py = (i32)roundf((u->planets[i].y - cy));
        if(px >= -10 && px < SCREEN_COLS+10 && py >= -10 && py < SCREEN_ROWS+10){
            render_planet_at(&u->planets[i], px, py);
        }
    }
    
    // Ship
    draw_char_color(SCREEN_COLS/2, SCREEN_ROWS/2, ship_dir, (Color)COLOR_WHITE);
}

void render_hud(void *state_ptr){
    GameState *state = (GameState*)state_ptr;
    f32 sx = state->ship_x, sy = state->ship_y;
    Universe *u = &state->universe;
    
    // Show RAM usage in top-right corner
    char ram_buffer[32];
    get_memory_usage(ram_buffer, sizeof(ram_buffer));
    draw_string(SCREEN_COLS - strlen(ram_buffer) - 1, 0, ram_buffer, (Color)COLOR_CYAN);
    
    // Show planet debug info in top-left corner
    char planet_buffer[64];
    snprintf(planet_buffer, sizeof(planet_buffer), "Planets: %d/%d", u->planet_count, MAX_CACHED_PLANETS);
    draw_string(0, 1, planet_buffer, (Color)COLOR_YELLOW);
    
    i32 y = SCREEN_ROWS - 14;  // Start higher to avoid overlap
    
    // Show nearest planet
    f32 dist;
    Planet *near = find_nearest_planet(u, sx, sy, &dist);
    if(near){
        DeltaLog tmpLog;
        load_deltas(near, &tmpLog);
        i32 alive, rocks, holes;
        summarize_effects(near, &tmpLog, &alive, &rocks, &holes);
        
        // Calculate direction to nearest planet
        f32 dx = near->x - sx;
        f32 dy = near->y - sy;
        f32 angle = atan2f(dy, dx) * 180.0f / 3.14159265f;
        const char* dir = "?";
        if(angle >= -22.5f && angle < 22.5f) dir = "E";
        else if(angle >= 22.5f && angle < 67.5f) dir = "SE";
        else if(angle >= 67.5f && angle < 112.5f) dir = "S";
        else if(angle >= 112.5f && angle < 157.5f) dir = "SW";
        else if(angle >= 157.5f || angle < -157.5f) dir = "W";
        else if(angle >= -157.5f && angle < -112.5f) dir = "NW";
        else if(angle >= -112.5f && angle < -67.5f) dir = "N";
        else if(angle >= -67.5f && angle < -22.5f) dir = "NE";
        
        char buf[128];
        Color color = is_planet_visited(state, near) ? (Color)COLOR_CYAN : (Color)COLOR_YELLOW;
        snprintf(buf, sizeof(buf), "NEAREST: %s (%.1f %s)%s", near->id, dist, dir,
                 is_planet_visited(state, near) ? " [VISITED]" : "");
        draw_string(0, y++, buf, color);
        
        snprintf(buf, sizeof(buf), "%s %.0fC | Life:%d/%d", 
                 near->biome, near->temperature, alive, near->creature_count);
        draw_string(0, y++, buf, (Color)COLOR_WHITE);
        
        if(dist <= NEAR_RADIUS){
            draw_string(0, y++, "[1]Kill [2]Rock [3]Dig [R]Reload", (Color)COLOR_GREEN);
        }
        y++; // Extra space
    }
    
    // Show target info
    if(state->target_planet){
        f32 dx = state->target_planet->x - sx;
        f32 dy = state->target_planet->y - sy;
        f32 target_dist = sqrtf(dx*dx + dy*dy);
        f32 angle = atan2f(dy, dx) * 180.0f / 3.14159265f;
        const char* dir = "?";
        if(angle >= -22.5f && angle < 22.5f) dir = "E";
        else if(angle >= 22.5f && angle < 67.5f) dir = "SE";
        else if(angle >= 67.5f && angle < 112.5f) dir = "S";
        else if(angle >= 112.5f && angle < 157.5f) dir = "SW";
        else if(angle >= 157.5f || angle < -157.5f) dir = "W";
        else if(angle >= -157.5f && angle < -112.5f) dir = "NW";
        else if(angle >= -112.5f && angle < -67.5f) dir = "N";
        else if(angle >= -67.5f && angle < -22.5f) dir = "NE";
        
        char buf[128];
        snprintf(buf, sizeof(buf), "TARGET: %s (%.1f %s)", state->target_planet->id, target_dist, dir);
        draw_string(0, y++, buf, (Color)COLOR_RED);
        y++; // Extra space
    }
    
    // Show scan results if active
    if(state->scan_active){
        draw_string(0, y++, "=== SCAN RESULTS ===", (Color)COLOR_GREEN);
        for(i32 i=0; i<state->scan_count; i++){
            Planet *p = state->scan_results[i];
            f32 dx = p->x - sx;
            f32 dy = p->y - sy;
            f32 scan_dist = sqrtf(dx*dx + dy*dy);
            
            char buf[128];
            Color color = (i == state->scan_selected) ? (Color)COLOR_YELLOW : (Color)COLOR_WHITE;
            char marker = (i == state->scan_selected) ? '>' : ' ';
            char visited_marker = is_planet_visited(state, p) ? '*' : ' ';
            
            snprintf(buf, sizeof(buf), "%c%c%d: %s (%.1f)", marker, visited_marker, i+1, p->id, scan_dist);
            draw_string(0, y++, buf, color);
        }
        draw_string(0, y++, "X=Next ENTER=Target ESC=Cancel", (Color)COLOR_GRAY);
        y++; // Extra space
    }
    
    // Show visited planets list (when not scanning)
    if(!state->scan_active && state->visited_count > 0){
        draw_string(0, y++, "=== VISITED PLANETS ===", (Color)COLOR_GRAY);
        i32 max_show = (state->visited_count > 5) ? 5 : state->visited_count;
        for(i32 i=0; i<max_show; i++){
            Planet *p = state->visited[i];
            float dx = p->x - sx;
            float dy = p->y - sy;
            float visit_dist = sqrtf(dx*dx + dy*dy);
            
            char buf[128];
            Color color = (p == state->target_planet) ? (Color)COLOR_RED : (Color)COLOR_CYAN;
            char target_marker = (p == state->target_planet) ? '>' : ' ';
            
            snprintf(buf, sizeof(buf), "%c%d: %s (%.1f)", target_marker, i+1, p->id, visit_dist);
            draw_string(0, y++, buf, color);
        }
        if(state->visited_count > 5){
            char buf[64];
            snprintf(buf, sizeof(buf), "... and %d more", state->visited_count - 5);
            draw_string(0, y++, buf, (Color)COLOR_GRAY);
        }
        y++; // Extra space
    }
    
    // Show planet log viewer if active
    if(state->log_viewer_active && state->log_count > 0){
        clear_display(); // Clear everything for log view
        
        // Draw title
        draw_string(0, 0, "=== PLANET LOG ===", (Color)COLOR_YELLOW);
        
        PlanetLogEntry *entry = &state->planet_log[state->log_selected];
        
        // Show basic info
        char buf[128];
        snprintf(buf, sizeof(buf), "Planet: %s | Visits: %d", entry->planet_info.id, entry->visit_count);
        draw_string(0, 2, buf, (Color)COLOR_WHITE);
        
        snprintf(buf, sizeof(buf), "Biome: %s | Temp: %.0fC", entry->planet_info.biome, entry->planet_info.temperature);
        draw_string(0, 3, buf, (Color)COLOR_CYAN);
        
        // Show planet visual if available
        if(entry->has_snapshot){
            i32 start_x = 2;
            i32 start_y = 5;
            
            for(i32 y=0; y<PLANET_SNAPSHOT_SIZE; y++){
                for(i32 x=0; x<PLANET_SNAPSHOT_SIZE; x++){
                    i32 px = start_x + x;
                    i32 py = start_y + y;
                    if(px < SCREEN_COLS && py < SCREEN_ROWS-3){
                        SnapshotCell *cell = &entry->visual[y][x];
                        if(cell->ch != ' '){
                            Color color = {cell->r, cell->g, cell->b};
                            draw_char_color(px, py, cell->ch, color);
                        }
                    }
                }
            }
        } else {
            draw_string(2, 5, "No visual captured", (Color)COLOR_GRAY);
        }
        
        // Show navigation info
        snprintf(buf, sizeof(buf), "Entry %d/%d", state->log_selected + 1, state->log_count);
        draw_string(SCREEN_COLS - 15, 0, buf, (Color)COLOR_GRAY);
        
        // Show additional planet info on right side
        i32 info_x = PLANET_SNAPSHOT_SIZE + 5;
        snprintf(buf, sizeof(buf), "Creatures: %d", entry->planet_info.creature_count);
        draw_string(info_x, 5, buf, (Color)COLOR_WHITE);
        
        snprintf(buf, sizeof(buf), "Terrain Var: %.2f", entry->planet_info.terrain_variance);
        draw_string(info_x, 6, buf, (Color)COLOR_WHITE);
        
        // Controls
        draw_string(0, SCREEN_ROWS-3, "W/S=Navigate  ENTER=Target  ESC=Close", (Color)COLOR_GRAY);
        draw_string(0, SCREEN_ROWS-2, "Log Viewer Mode", (Color)COLOR_YELLOW);
        return; // Skip normal HUD rendering
    }
    
    // Normal HUD controls
    if(state->scan_active){
        draw_string(0, SCREEN_ROWS-2, "Scan Mode: X=Next  ENTER=Target  ESC=Cancel", (Color)COLOR_GRAY);
    } else if(state->log_count > 0) {
        draw_string(0, SCREEN_ROWS-2, "WASD=Move  X=Scan  L=Log  1-9=Target  Q=Quit", (Color)COLOR_GRAY);
    } else if(state->visited_count > 0) {
        draw_string(0, SCREEN_ROWS-2, "WASD=Move  X=Scan  1-9=Target Visited  Q=Quit", (Color)COLOR_GRAY);
    } else {
        draw_string(0, SCREEN_ROWS-2, "WASD=Move  X=Scan  H=Help  Q=Quit", (Color)COLOR_GRAY);
    }
}

void capture_planet_visual(const Planet *p, void *snapshot_cells){
    SnapshotCell (*visual)[PLANET_SNAPSHOT_SIZE] = (SnapshotCell (*)[PLANET_SNAPSHOT_SIZE])snapshot_cells;
    
    i32 cx = PLANET_SNAPSHOT_SIZE / 2;
    i32 cy = PLANET_SNAPSHOT_SIZE / 2;
    i32 radius = 8;
    
    // Clear the visual first
    for(i32 y=0; y<PLANET_SNAPSHOT_SIZE; y++){
        for(i32 x=0; x<PLANET_SNAPSHOT_SIZE; x++){
            visual[y][x].ch = ' ';
            visual[y][x].r = 0;
            visual[y][x].g = 0;
            visual[y][x].b = 0;
        }
    }
    
    // Get biome colors (same logic as render_planet_at)
    Color outer_col, middle_col, inner_col;
    char outer_char, middle_char, inner_char, fill_char;
    
    if(strcmp(p->biome, "Lush") == 0){
        outer_col = (Color)COLOR_GREEN;
        middle_col = (Color)COLOR_GREEN;
        inner_col = (Color)COLOR_YELLOW;
        outer_char = '#'; middle_char = '*'; inner_char = 'w'; fill_char = '.';
    } else if(strcmp(p->biome, "Desert") == 0){
        outer_col = (Color)COLOR_YELLOW;
        middle_col = (Color)COLOR_YELLOW;
        inner_col = (Color)COLOR_YELLOW;
        outer_char = '~'; middle_char = '='; inner_char = '-'; fill_char = '.';
    } else if(strcmp(p->biome, "Frozen") == 0){
        outer_col = (Color)COLOR_CYAN;
        middle_col = (Color)COLOR_CYAN;
        inner_col = (Color)COLOR_WHITE;
        outer_char = '*'; middle_char = '+'; inner_char = 'x'; fill_char = '.';
    } else if(strcmp(p->biome, "Toxic") == 0){
        outer_col = (Color)COLOR_GREEN;
        middle_col = (Color)COLOR_YELLOW;
        inner_col = (Color)COLOR_RED;
        outer_char = '&'; middle_char = '%'; inner_char = '!'; fill_char = '~';
    } else if(strcmp(p->biome, "Volcanic") == 0){
        outer_col = (Color)COLOR_RED;
        middle_col = (Color)COLOR_YELLOW;
        inner_col = (Color)COLOR_RED;
        outer_char = 'M'; middle_char = 'A'; inner_char = '^'; fill_char = 'v';
    } else {
        outer_col = (Color)COLOR_BLUE;
        middle_col = (Color)COLOR_CYAN;
        inner_col = (Color)COLOR_BLUE;
        outer_char = '~'; middle_char = 'o'; inner_char = '~'; fill_char = '.';
    }
    
    // Draw planet layers into snapshot
    for(i32 y=-radius; y<=radius; y++){
        for(i32 x=-radius; x<=radius; x++){
            i32 px = cx + x;
            i32 py = cy + y;
            if(px >= 0 && px < PLANET_SNAPSHOT_SIZE && py >= 0 && py < PLANET_SNAPSHOT_SIZE){
                f32 dist = sqrtf(x*x + y*y);
                if(dist >= radius-0.5f && dist <= radius+0.5f){
                    visual[py][px].ch = outer_char;
                    visual[py][px].r = outer_col.r;
                    visual[py][px].g = outer_col.g;
                    visual[py][px].b = outer_col.b;
                } else if(dist >= radius-1.5f && dist <= radius-0.5f){
                    visual[py][px].ch = middle_char;
                    visual[py][px].r = middle_col.r;
                    visual[py][px].g = middle_col.g;
                    visual[py][px].b = middle_col.b;
                } else if(dist >= radius-2.5f && dist <= radius-1.5f){
                    visual[py][px].ch = inner_char;
                    visual[py][px].r = inner_col.r;
                    visual[py][px].g = inner_col.g;
                    visual[py][px].b = inner_col.b;
                } else if(dist < radius-2.5f){
                    if((x+y) % 3 == 0 && fill_char != '.'){
                        visual[py][px].ch = fill_char;
                        visual[py][px].r = inner_col.r;
                        visual[py][px].g = inner_col.g;
                        visual[py][px].b = inner_col.b;
                    } else {
                        visual[py][px].ch = '.';
                        visual[py][px].r = 128;
                        visual[py][px].g = 128;
                        visual[py][px].b = 128;
                    }
                }
            }
        }
    }
    
    // Add planet ID in center
    i32 id_len = strlen(p->id);
    i32 start_x = cx - id_len/2;
    for(i32 i=0; i<id_len && start_x+i < PLANET_SNAPSHOT_SIZE; i++){
        if(start_x+i >= 0){
            visual[cy][start_x+i].ch = p->id[i];
            visual[cy][start_x+i].r = 255;
            visual[cy][start_x+i].g = 255;
            visual[cy][start_x+i].b = 255;
        }
    }
}

// -------------- SDL Rendering -----------
void render_to_sdl(SDL_Renderer *renderer, TTF_Font *font){
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    
    for(i32 y=0; y<SCREEN_ROWS; y++){
        for(i32 x=0; x<SCREEN_COLS; x++){
            Cell *c = &display[y][x];
            if(c->ch == ' ') continue;
            
            // Render character using TTF
            char text[2] = {c->ch, '\0'};
            SDL_Color color = {c->fg.r, c->fg.g, c->fg.b, 255};
            SDL_Surface *text_surface = TTF_RenderText_Solid(font, text, color);
            if(text_surface){
                SDL_Texture *text_texture = SDL_CreateTextureFromSurface(renderer, text_surface);
                if(text_texture){
                    SDL_Rect dst = {x * CHAR_WIDTH, y * CHAR_HEIGHT, text_surface->w, text_surface->h};
                    SDL_RenderCopy(renderer, text_texture, NULL, &dst);
                    SDL_DestroyTexture(text_texture);
                }
                SDL_FreeSurface(text_surface);
            }
        }
    }
    
    SDL_RenderPresent(renderer);
}
