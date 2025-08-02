#include "planet.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

// -------------- Planet Generation -------
void seed_to_id(uint64_t seed, char out[32]){
    unsigned idp = (unsigned)((seed>>16)&0xFFFFu);
    snprintf(out,32,"PX-%04X", idp);
}

void gen_planet_from_seed(uint64_t seed, Planet *p){
    uint64_t rng=seed;
    seed_to_id(seed,p->id); 
    p->seed=seed;

    static const char *biomes[]={"Lush","Desert","Frozen","Toxic","Volcanic","Oceanic"};
    int b = (int)(xorshift64(&rng)%6ULL);
    snprintf(p->biome,sizeof(p->biome),"%s",biomes[b]);

    float base=0.f;
    switch(b){
        case 0: base=22;break; 
        case 1: base=45;break; 
        case 2: base=-30;break;
        case 3: base=38;break; 
        case 4: base=60;break; 
        case 5: base=12;break;
    }
    p->temperature = base + ((int)(xorshift64(&rng)%1000ULL)-500)/100.0f;
    p->terrain_variance = (float)(xorshift64(&rng)%1000ULL)/1000.0f;
    p->creature_count = (int)(xorshift64(&rng)%21ULL);

    p->style = (PlanetStyle)(xorshift64(&rng)%3ULL);

    uint64_t rx = xorshift64(&rng), ry = xorshift64(&rng);
    p->x = (float)((int64_t)(rx & 0x7FFFFFFF) - 0x3FFFFFFF) * (WORLD_RADIUS/0x3FFFFFFF);
    p->y = (float)((int64_t)(ry & 0x7FFFFFFF) - 0x3FFFFFFF) * (WORLD_RADIUS/0x3FFFFFFF);
}

uint64_t trait_hash(const Planet *p){
    char buf[128];
    snprintf(buf,sizeof(buf),"%s|%.2f|%.3f|%d|%u",
             p->biome,p->temperature,p->terrain_variance,p->creature_count,(unsigned)p->style);
    return fnv1a64(buf,strlen(buf));
}

void summarize_effects(const Planet *p, const DeltaLog *d, int *alive,int *rocks,int *holes){
    int k=0,r=0,h=0; 
    for(int i=0;i<d->count;i++){
        switch(d->actions[i].type){
            case ACT_KILL_ANIMAL: k++; break;
            case ACT_ADD_ROCK:    r++; break;
            case ACT_DIG_HOLE:    h++; break;
        }
    }
    int a = p->creature_count - k; 
    if(a<0) a=0;
    if(alive)*alive=a; 
    if(rocks)*rocks=r; 
    if(holes)*holes=h;
}

// -------------- Universe ---------------
void gen_universe(uint64_t useed, Universe *u){
    u->universe_seed=useed; 
    u->count=MAX_PLANETS;
    uint64_t rng=useed?useed:0x123456789ABCDEF0ULL;
    for(int i=0;i<MAX_PLANETS;i++){
        uint64_t pseed = xorshift64(&rng);
        gen_planet_from_seed(pseed, &u->planets[i]);
    }
}

Planet* find_nearest_planet(Universe *u, float sx, float sy, float *out_dist){
    Planet *best=NULL; 
    float bd=1e30f;
    for(int i=0;i<u->count;i++){
        float dx=u->planets[i].x - sx, dy=u->planets[i].y - sy;
        float d=sqrtf(dx*dx+dy*dy);
        if(d<bd){ bd=d; best=&u->planets[i]; }
    }
    if(out_dist)*out_dist=bd;
    return best;
}

Planet* find_next_nearest_planet(Universe *u, float sx, float sy, Planet *current, float *out_dist){
    Planet *best=NULL; 
    float bd=1e30f;
    for(int i=0;i<u->count;i++){
        if(&u->planets[i] == current) continue;
        float dx=u->planets[i].x - sx, dy=u->planets[i].y - sy;
        float d=sqrtf(dx*dx+dy*dy);
        if(d<bd){ bd=d; best=&u->planets[i]; }
    }
    if(out_dist)*out_dist=bd;
    return best;
}

void find_closest_planets(Universe *u, float sx, float sy, Planet** results, int max_count, int* out_count){
    typedef struct { Planet* planet; float dist; } PlanetDist;
    PlanetDist sorted[MAX_PLANETS];
    
    // Calculate distances
    for(int i=0; i<u->count; i++){
        float dx = u->planets[i].x - sx;
        float dy = u->planets[i].y - sy;
        sorted[i].planet = &u->planets[i];
        sorted[i].dist = sqrtf(dx*dx + dy*dy);
    }
    
    // Simple bubble sort by distance
    for(int i=0; i<u->count-1; i++){
        for(int j=0; j<u->count-i-1; j++){
            if(sorted[j].dist > sorted[j+1].dist){
                PlanetDist temp = sorted[j];
                sorted[j] = sorted[j+1];
                sorted[j+1] = temp;
            }
        }
    }
    
    // Copy results
    int count = (max_count < u->count) ? max_count : u->count;
    for(int i=0; i<count; i++){
        results[i] = sorted[i].planet;
    }
    if(out_count) *out_count = count;
}
