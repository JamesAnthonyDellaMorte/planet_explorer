#ifndef SAVE_H
#define SAVE_H

#include "planet.h"
#include "game.h"  // For PlanetLogEntry

// -------------- Save System -------------
void ensure_save_dir(void);
void save_path_for(const char *pid, char out[256]);
void save_deltas(const Planet *p, const DeltaLog *d);
void load_deltas(const Planet *p, DeltaLog *out);

// -------------- Log System -------------
void ensure_log_dir(void);
void log_path_for(u32 planet_seed, char out[256]);
void save_planet_log(const PlanetLogEntry *entry);
bool load_planet_log(u32 planet_seed, PlanetLogEntry *out);
i32 load_all_planet_logs(PlanetLogEntry *entries, i32 max_entries);

#endif
