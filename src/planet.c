#include "planet.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

// -------------- Planet Generation -------
void seed_to_id(u64 seed, char out[32]){
    u32 idp = (u32)((seed>>16)&0xFFFFu);
    snprintf(out,32,"PX-%04X", idp);
}

void gen_planet_from_seed(u64 seed, Planet *p){
    u64 rng=seed;
    seed_to_id(seed,p->id); 
    p->seed=seed;

    static const char *biomes[]={"Lush","Desert","Frozen","Toxic","Volcanic","Oceanic"};
    i32 b = (i32)(xorshift64(&rng)%6ULL);
    snprintf(p->biome,sizeof(p->biome),"%s",biomes[b]);

    f32 base=0.f;
    switch(b){
        case 0: base=22;break; 
        case 1: base=45;break; 
        case 2: base=-30;break;
        case 3: base=38;break; 
        case 4: base=60;break; 
        case 5: base=12;break;
    }
    p->temperature = base + ((i32)(xorshift64(&rng)%1000ULL)-500)/100.0f;
    p->terrain_variance = (f32)(xorshift64(&rng)%1000ULL)/1000.0f;
    p->creature_count = (i32)(xorshift64(&rng)%21ULL);

    p->style = (PlanetStyle)(xorshift64(&rng)%3ULL);

    // Position will be set by chunk generation, not here
    p->x = 0.0f;
    p->y = 0.0f;
    p->chunk_x = 0;
    p->chunk_y = 0;
    p->in_use = false;
}

u64 trait_hash(const Planet *p){
    char buf[128];
    snprintf(buf,sizeof(buf),"%s|%.2f|%.3f|%d|%u",
             p->biome,p->temperature,p->terrain_variance,p->creature_count,(u32)p->style);
    return fnv1a64(buf,strlen(buf));
}

void summarize_effects(const Planet *p, const DeltaLog *d, i32 *alive,i32 *rocks,i32 *holes){
    i32 k=0,r=0,h=0; 
    for(i32 i=0;i<d->count;i++){
        switch(d->actions[i].type){
            case ACT_KILL_ANIMAL: k++; break;
            case ACT_ADD_ROCK:    r++; break;
            case ACT_DIG_HOLE:    h++; break;
        }
    }
    i32 a = p->creature_count - k; 
    if(a<0) a=0;
    if(alive)*alive=a; 
    if(rocks)*rocks=r; 
    if(holes)*holes=h;
}

// -------------- Infinite Universe ---------------
u64 get_chunk_seed(u64 universe_seed, i32 chunk_x, i32 chunk_y) {
    // Create deterministic seed for this chunk
    u64 seed = universe_seed;
    seed = fnv1a64(&chunk_x, sizeof(chunk_x)) ^ seed;
    seed = fnv1a64(&chunk_y, sizeof(chunk_y)) ^ seed;
    return seed;
}

void gen_chunk_planets(Universe *u, i32 chunk_x, i32 chunk_y) {
    u64 chunk_seed = get_chunk_seed(u->universe_seed, chunk_x, chunk_y);
    u64 rng = chunk_seed;
    
    // Determine how many planets in this chunk (2-6, guaranteed planets)
    i32 planet_count = 2 + (i32)(xorshift64(&rng) % 5);
    
    for(i32 p = 0; p < planet_count; p++) {
        // Find empty slot in planet cache
        i32 slot = -1;
        for(i32 i = 0; i < MAX_CACHED_PLANETS; i++) {
            if(!u->planets[i].in_use) {
                slot = i;
                break;
            }
        }
        
        if(slot == -1) {
            // Cache full, find and remove farthest planet
            slot = 0;
            f32 farthest_dist = 0.0f;
            i32 player_chunk_x = (i32)(u->last_gen_x / CHUNK_SIZE);
            i32 player_chunk_y = (i32)(u->last_gen_y / CHUNK_SIZE);
            
            for(i32 i = 0; i < MAX_CACHED_PLANETS; i++) {
                if(!u->planets[i].in_use) continue;
                
                // Calculate distance from player's current chunk
                i32 chunk_dist_x = u->planets[i].chunk_x - player_chunk_x;
                i32 chunk_dist_y = u->planets[i].chunk_y - player_chunk_y;
                f32 chunk_dist = sqrtf((f32)(chunk_dist_x*chunk_dist_x + chunk_dist_y*chunk_dist_y));
                
                if(chunk_dist > farthest_dist) {
                    farthest_dist = chunk_dist;
                    slot = i;
                }
            }
            
            // Unload the farthest planet
            u->planets[slot].in_use = false;
            u->planet_count--;
            u->total_unloaded++;
        }
        
        // Generate planet
        u64 planet_seed = xorshift64(&rng);
        gen_planet_from_seed(planet_seed, &u->planets[slot]);
        
        // Set position within chunk
        f32 chunk_world_x = chunk_x * CHUNK_SIZE;
        f32 chunk_world_y = chunk_y * CHUNK_SIZE;
        f32 offset_x = ((f32)(xorshift64(&rng) % 1000) / 1000.0f) * CHUNK_SIZE;
        f32 offset_y = ((f32)(xorshift64(&rng) % 1000) / 1000.0f) * CHUNK_SIZE;
        
        u->planets[slot].x = chunk_world_x + offset_x;
        u->planets[slot].y = chunk_world_y + offset_y;
        u->planets[slot].chunk_x = chunk_x;
        u->planets[slot].chunk_y = chunk_y;
        u->planets[slot].in_use = true;
        
        u->planet_count++;
        u->total_loaded++;
    }
}

void gen_universe(u64 useed, Universe *u){
    u->universe_seed = useed; 
    u->planet_count = 0;
    u->chunk_count = 0;
    u->last_gen_x = 0.0f;
    u->last_gen_y = 0.0f;
    u->total_loaded = 0;
    u->total_unloaded = 0;
    
    // Clear all planets
    for(i32 i = 0; i < MAX_CACHED_PLANETS; i++) {
        u->planets[i].in_use = false;
    }
    
    // Clear chunk tracking
    for(i32 i = 0; i < MAX_CHUNKS; i++) {
        u->chunks[i].generated = false;
    }
}

void update_universe(Universe *u, f32 player_x, f32 player_y) {
    // Always generate on first call (when last_gen is 0,0)
    f32 dx = player_x - u->last_gen_x;
    f32 dy = player_y - u->last_gen_y;
    f32 dist = sqrtf(dx*dx + dy*dy);
    
    // Generate if first time or player moved significantly
    if(dist < CHUNK_SIZE * 0.5f && u->chunk_count > 0) return;
    
    u->last_gen_x = player_x;
    u->last_gen_y = player_y;
    
    // Calculate chunks to generate around player
    i32 player_chunk_x = (i32)(player_x / CHUNK_SIZE);
    i32 player_chunk_y = (i32)(player_y / CHUNK_SIZE);
    
    i32 chunk_radius = (i32)(GENERATION_RADIUS / CHUNK_SIZE) + 1;
    
    // Generate chunks in radius around player
    for(i32 cy = player_chunk_y - chunk_radius; cy <= player_chunk_y + chunk_radius; cy++) {
        for(i32 cx = player_chunk_x - chunk_radius; cx <= player_chunk_x + chunk_radius; cx++) {
            // Check if chunk already generated
            bool already_generated = false;
            for(i32 i = 0; i < u->chunk_count; i++) {
                if(u->chunks[i].x == cx && u->chunks[i].y == cy && u->chunks[i].generated) {
                    already_generated = true;
                    break;
                }
            }
            
            if(!already_generated) {
                gen_chunk_planets(u, cx, cy);
                
                // Track this chunk (if we have space)
                if(u->chunk_count < MAX_CHUNKS) {
                    u->chunks[u->chunk_count].x = cx;
                    u->chunks[u->chunk_count].y = cy;
                    u->chunks[u->chunk_count].generated = true;
                    u->chunk_count++;
                }
            }
        }
    }
}

Planet* find_nearest_planet(Universe *u, f32 sx, f32 sy, f32 *out_dist){
    Planet *best=NULL; 
    f32 bd=1e30f;
    for(i32 i=0;i<MAX_CACHED_PLANETS;i++){
        if(!u->planets[i].in_use) continue;
        f32 dx=u->planets[i].x - sx, dy=u->planets[i].y - sy;
        f32 d=sqrtf(dx*dx+dy*dy);
        if(d<bd){ bd=d; best=&u->planets[i]; }
    }
    if(out_dist)*out_dist=bd;
    return best;
}

Planet* find_next_nearest_planet(Universe *u, f32 sx, f32 sy, Planet *current, f32 *out_dist){
    Planet *best=NULL; 
    f32 bd=1e30f;
    for(i32 i=0;i<MAX_CACHED_PLANETS;i++){
        if(!u->planets[i].in_use) continue;
        if(&u->planets[i] == current) continue;
        f32 dx=u->planets[i].x - sx, dy=u->planets[i].y - sy;
        f32 d=sqrtf(dx*dx+dy*dy);
        if(d<bd){ bd=d; best=&u->planets[i]; }
    }
    if(out_dist)*out_dist=bd;
    return best;
}

void find_closest_planets(Universe *u, f32 sx, f32 sy, Planet** results, i32 max_count, i32* out_count){
    typedef struct { Planet* planet; f32 dist; } PlanetDist;
    PlanetDist sorted[MAX_CACHED_PLANETS];
    
    // Calculate distances
    i32 active_count = 0;
    for(i32 i=0; i<MAX_CACHED_PLANETS; i++){
        if(!u->planets[i].in_use) continue;
        f32 dx = u->planets[i].x - sx;
        f32 dy = u->planets[i].y - sy;
        sorted[active_count].planet = &u->planets[i];
        sorted[active_count].dist = sqrtf(dx*dx + dy*dy);
        active_count++;
    }
    
    // Simple bubble sort by distance
    for(i32 i=0; i<active_count-1; i++){
        for(i32 j=0; j<active_count-i-1; j++){
            if(sorted[j].dist > sorted[j+1].dist){
                PlanetDist temp = sorted[j];
                sorted[j] = sorted[j+1];
                sorted[j+1] = temp;
            }
        }
    }
    
    // Copy results
    i32 count = (max_count < active_count) ? max_count : active_count;
    for(i32 i=0; i<count; i++){
        results[i] = sorted[i].planet;
    }
    if(out_count) *out_count = count;
}
