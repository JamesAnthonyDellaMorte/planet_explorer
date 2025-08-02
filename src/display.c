#include "display.h"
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
    
    // Planet ID
    draw_string(px-strlen(p->id)/2, py, p->id, (Color)COLOR_WHITE);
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

void render_hud(Universe *u, float sx, float sy, int scan_index){
    (void)scan_index; // Will be used for scan display later
    
    // Find nearest planets
    float dist1, dist2;
    Planet *near = find_nearest_planet(u, sx, sy, &dist1);
    Planet *next_near = find_next_nearest_planet(u, sx, sy, near, &dist2);
    
    int y = SCREEN_ROWS - 10;
    
    if(near){
        DeltaLog tmpLog;
        load_deltas(near, &tmpLog);
        int alive, rocks, holes;
        summarize_effects(near, &tmpLog, &alive, &rocks, &holes);
        
        char buf[128];
        snprintf(buf, sizeof(buf), "=== NEAREST: %s  Distance: %.2f ===", near->id, dist1);
        draw_string(0, y++, buf, (Color)COLOR_YELLOW);
        
        snprintf(buf, sizeof(buf), "Biome=%s  Temp=%.2fC  Creatures: %d/%d", 
                 near->biome, near->temperature, alive, near->creature_count);
        draw_string(0, y++, buf, (Color)COLOR_WHITE);
        
        if(dist1 <= NEAR_RADIUS){
            draw_string(0, y++, "Near! [1]=kill [2]=rock [3]=dig [R]=reload", (Color)COLOR_GREEN);
        }
    }
    
    y++;
    if(next_near){
        float dx = next_near->x - sx;
        float dy = next_near->y - sy;
        float angle = atan2f(dy, dx) * 180.0f / 3.14159265f;
        const char* dir = "?";
        if(angle >= -22.5f && angle < 22.5f) dir = "East";
        else if(angle >= 22.5f && angle < 67.5f) dir = "SE";
        else if(angle >= 67.5f && angle < 112.5f) dir = "South";
        else if(angle >= 112.5f && angle < 157.5f) dir = "SW";
        else if(angle >= 157.5f || angle < -157.5f) dir = "West";
        else if(angle >= -157.5f && angle < -112.5f) dir = "NW";
        else if(angle >= -112.5f && angle < -67.5f) dir = "North";
        else if(angle >= -67.5f && angle < -22.5f) dir = "NE";
        
        char buf[128];
        snprintf(buf, sizeof(buf), "=== NEXT: %s  %.2f %s ===", next_near->id, dist2, dir);
        draw_string(0, y++, buf, (Color)COLOR_CYAN);
    }
    
    // Controls
    draw_string(0, SCREEN_ROWS-2, "WASD=fly X=scan H=help Q=quit", (Color)COLOR_GRAY);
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
