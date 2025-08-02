#ifndef SAVE_H
#define SAVE_H

#include "planet.h"

// -------------- Save System -------------
void ensure_save_dir(void);
void save_path_for(const char *pid, char out[256]);
void save_deltas(const Planet *p, const DeltaLog *d);
void load_deltas(const Planet *p, DeltaLog *out);

#endif
