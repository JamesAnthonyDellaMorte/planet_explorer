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
    uint64_t seed;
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
    uint64_t universe_seed;
    Planet   planets[MAX_PLANETS];
    int      count;
} Universe;

// -------------- Functions ---------------
void seed_to_id(uint64_t seed, char out[32]);
void gen_planet_from_seed(uint64_t seed, Planet *p);
uint64_t trait_hash(const Planet *p);
void summarize_effects(const Planet *p, const DeltaLog *d, int *alive, int *rocks, int *holes);

// Universe functions
void gen_universe(uint64_t useed, Universe *u);
Planet* find_nearest_planet(Universe *u, float sx, float sy, float *out_dist);
Planet* find_next_nearest_planet(Universe *u, float sx, float sy, Planet *current, float *out_dist);
void find_closest_planets(Universe *u, float sx, float sy, Planet** results, int max_count, int* out_count);

#endif
