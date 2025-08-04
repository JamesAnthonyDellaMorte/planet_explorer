#ifndef PLANET_H
#define PLANET_H

#include "common.h"

// -------------- Types ------------------
typedef enum { STYLE_CIRCLE=0, STYLE_ASD=1, STYLE_QQR=2 } PlanetStyle;
typedef enum { ACT_KILL_ANIMAL, ACT_ADD_ROCK, ACT_DIG_HOLE } ActionType;

typedef struct {
    ActionType type;
    i32        target_id;
} Action;

typedef struct {
    char   id[32];
    u64 seed;
    char   biome[16];
    f32  temperature;
    f32  terrain_variance;
    i32    creature_count;
    PlanetStyle style;
    f32  x, y;
} Planet;

typedef struct {
    Action actions[MAX_ACTIONS];
    i32    count;
} DeltaLog;

typedef struct {
    u64 universe_seed;
    Planet   planets[MAX_PLANETS];
    i32      count;
} Universe;

// -------------- Functions ---------------
void seed_to_id(u64 seed, char out[32]);
void gen_planet_from_seed(u64 seed, Planet *p);
u64 trait_hash(const Planet *p);
void summarize_effects(const Planet *p, const DeltaLog *d, i32 *alive, i32 *rocks, i32 *holes);

// Universe functions
void gen_universe(u64 useed, Universe *u);
Planet* find_nearest_planet(Universe *u, f32 sx, f32 sy, f32 *out_dist);
Planet* find_next_nearest_planet(Universe *u, f32 sx, f32 sy, Planet *current, f32 *out_dist);
void find_closest_planets(Universe *u, f32 sx, f32 sy, Planet** results, i32 max_count, i32* out_count);

#endif
