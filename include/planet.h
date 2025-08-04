#ifndef PLANET_H
#define PLANET_H

#include "common.h"

// -------------- Types ------------------
typedef enum { STYLE_CIRCLE=0, STYLE_ASD=1, STYLE_QQR=2 } PlanetStyle;
typedef enum { ACT_KILL_ANIMAL, ACT_ADD_ROCK, ACT_DIG_HOLE } ActionType;

typedef struct {
    ActionType type;
    int        target_id;
} Action;

typedef struct {
    char   id[32];
    u64 seed;
    char   biome[16];
    float  temperature;
    float  terrain_variance;
    int    creature_count;
    PlanetStyle style;
    float  x, y;
} Planet;

typedef struct {
    Action actions[MAX_ACTIONS];
    int    count;
} DeltaLog;

typedef struct {
    u64 universe_seed;
    Planet   planets[MAX_PLANETS];
    int      count;
} Universe;

// -------------- Functions ---------------
void seed_to_id(u64 seed, char out[32]);
void gen_planet_from_seed(u64 seed, Planet *p);
u64 trait_hash(const Planet *p);
void summarize_effects(const Planet *p, const DeltaLog *d, int *alive, int *rocks, int *holes);

// Universe functions
void gen_universe(u64 useed, Universe *u);
Planet* find_nearest_planet(Universe *u, float sx, float sy, float *out_dist);
Planet* find_next_nearest_planet(Universe *u, float sx, float sy, Planet *current, float *out_dist);
void find_closest_planets(Universe *u, float sx, float sy, Planet** results, int max_count, int* out_count);

#endif
