#include "display.h"
#include "game.h"
#include "save.h"
#include <string.h>
#include <math.h>

// Global display buffer
Cell display[SCREEN_ROWS][SCREEN_COLS];

// -------------- Display Functions -------
void clear_display(void){
    Color black = COLOR_BLACK;
    for(int y=0; y<SCREEN_ROWS; y++){
        for(int x=0; x<SCREEN_COLS; x++){
            display[y][x].ch = ' ';
            display[y][x].fg = (Color)COLOR_WHITE;
            display[y][x].bg = black;
        }
    }
}

void draw_char_color(int x, int y, char ch, Color fg){
    if(x>=0 && y>=0 && x<SCREEN_COLS && y<SCREEN_ROWS){
        display[y][x].ch = ch;
        display[y][x].fg = fg;
    }
}

void draw_string(int x, int y, const char *str, Color fg){
    for(int i=0; str[i] && x+i<SCREEN_COLS; i++){
        draw_char_color(x+i, y, str[i], fg);
    }
}

void draw_char(int x, int y, char ch){
    draw_char_color(x, y, ch, (Color)COLOR_WHITE);
}

// -------------- Rendering --------------
void draw_circle_color(int cx, int cy, int radius, char ch, Color col){
    for(int y=-radius; y<=radius; y++){
        for(int x=-radius; x<=radius; x++){
            float dist = sqrtf(x*x + y*y);
            if(dist >= radius-0.5f && dist <= radius+0.5f){
                draw_char_color(cx+x, cy+y, ch, col);
            }
        }
    }
}

void render_planet_at(const Planet *p, int px, int py){
    int radius = 8;
    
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
    for(int y=-radius+3; y<=radius-3; y++){
        for(int x=-radius+3; x<=radius-3; x++){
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
    int id_len = strlen(p->id);
    draw_string(px - id_len/2, py, p->id, (Color)COLOR_WHITE);
}

void render_scene(Universe *u, float sx, float sy, char ship_dir){
    clear_display();
    
    // View centered on ship
    float cx = sx - SCREEN_COLS/2.0f;
    float cy = sy - SCREEN_ROWS/2.0f;
    
    // Starfield
    for(int i=0; i<100; i++){
        uint64_t s = fnv1a64(&u->universe_seed,sizeof(u->universe_seed)) ^ i;
        int x = (int)(s % SCREEN_COLS);
        int y = (int)((s>>16) % SCREEN_ROWS);
        draw_char(x, y, '.');
    }
    
    // Planets
    for(int i=0; i<u->count; i++){
        int px = (int)roundf((u->planets[i].x - cx));
        int py = (int)roundf((u->planets[i].y - cy));
        if(px >= -10 && px < SCREEN_COLS+10 && py >= -10 && py < SCREEN_ROWS+10){
            render_planet_at(&u->planets[i], px, py);
        }
    }
    
    // Ship
    draw_char_color(SCREEN_COLS/2, SCREEN_ROWS/2, ship_dir, (Color)COLOR_WHITE);
}

void render_hud(void *state_ptr){
    GameState *state = (GameState*)state_ptr;
    float sx = state->ship_x, sy = state->ship_y;
    Universe *u = &state->universe;
    
    int y = SCREEN_ROWS - 14;  // Start higher to avoid overlap
    
    // Show nearest planet
    float dist;
    Planet *near = find_nearest_planet(u, sx, sy, &dist);
    if(near){
        DeltaLog tmpLog;
        load_deltas(near, &tmpLog);
        int alive, rocks, holes;
        summarize_effects(near, &tmpLog, &alive, &rocks, &holes);
        
        char buf[128];
        Color color = is_planet_visited(state, near) ? (Color)COLOR_CYAN : (Color)COLOR_YELLOW;
        snprintf(buf, sizeof(buf), "NEAREST: %s (%.1f)%s", near->id, dist, 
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
        float dx = state->target_planet->x - sx;
        float dy = state->target_planet->y - sy;
        float target_dist = sqrtf(dx*dx + dy*dy);
        float angle = atan2f(dy, dx) * 180.0f / 3.14159265f;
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
        for(int i=0; i<state->scan_count; i++){
            Planet *p = state->scan_results[i];
            float dx = p->x - sx;
            float dy = p->y - sy;
            float scan_dist = sqrtf(dx*dx + dy*dy);
            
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
        int max_show = (state->visited_count > 5) ? 5 : state->visited_count;
        for(int i=0; i<max_show; i++){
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
    
    // Controls
    if(state->scan_active){
        draw_string(0, SCREEN_ROWS-2, "Scan Mode: X=Next  ENTER=Target  ESC=Cancel", (Color)COLOR_GRAY);
    } else if(state->visited_count > 0) {
        draw_string(0, SCREEN_ROWS-2, "WASD=Move  X=Scan  1-9=Target Visited  Q=Quit", (Color)COLOR_GRAY);
    } else {
        draw_string(0, SCREEN_ROWS-2, "WASD=Move  X=Scan  H=Help  Q=Quit", (Color)COLOR_GRAY);
    }
}

// -------------- SDL Rendering -----------
void render_to_sdl(SDL_Renderer *renderer, TTF_Font *font){
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    
    for(int y=0; y<SCREEN_ROWS; y++){
        for(int x=0; x<SCREEN_COLS; x++){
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
