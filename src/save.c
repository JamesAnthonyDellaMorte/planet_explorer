#include "save.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>

#ifdef _WIN32
  #include <direct.h>
  #define MKDIR(path) _mkdir(path)
#else
  #include <sys/stat.h>
  #define MKDIR(path) mkdir(path, 0777)
#endif

// -------------- Saves ------------------
void ensure_save_dir(void){ 
    (void)MKDIR(SAVE_DIR); 
}

void save_path_for(const char *pid, char out[256]){ 
    snprintf(out,256,SAVE_DIR"/%s.mods",pid); 
}

void save_deltas(const Planet *p, const DeltaLog *d){
    ensure_save_dir();
    char path[256]; 
    save_path_for(p->id,path);
    FILE *f=fopen(path,"w"); 
    if(!f) return;
    
    fprintf(f,"SEED 0x%08X\n",(u32)p->seed);
    for(i32 i=0;i<d->count;i++){
        const char*name = d->actions[i].type==ACT_KILL_ANIMAL?"kill animal":
                          d->actions[i].type==ACT_ADD_ROCK?   "add rock":"dig hole";
        fprintf(f,"ACTION %s %d\n", name, d->actions[i].target_id);
    }
    fclose(f);
}

void load_deltas(const Planet *p, DeltaLog *out){
    char path[256]; 
    save_path_for(p->id,path);
    FILE *f=fopen(path,"r");
    out->count=0;
    if(!f) return;

    char line[256];
    while(fgets(line,sizeof(line),f)){
        if(strncmp(line,"ACTION",6)==0){
            if(out->count>=MAX_ACTIONS) continue;
            Action a; 
            i32 v=-1;
            if(sscanf(line,"ACTION kill animal %d",&v)==1){ 
                a.type=ACT_KILL_ANIMAL; 
                a.target_id=v; 
            }
            else if(sscanf(line,"ACTION add rock %d",&v)==1){ 
                a.type=ACT_ADD_ROCK; 
                a.target_id=v; 
            }
            else if(sscanf(line,"ACTION dig hole %d",&v)==1){ 
                a.type=ACT_DIG_HOLE; 
                a.target_id=v; 
            }
            else continue;
            out->actions[out->count++]=a;
        }
    }
    fclose(f);
}

// -------------- Log System ------------------
void ensure_log_dir(void){ 
    (void)MKDIR(LOG_DIR); 
}

void log_path_for(u32 planet_seed, char out[256]){ 
    snprintf(out, 256, LOG_DIR"/%08X.log", planet_seed); 
}

void save_planet_log(const PlanetLogEntry *entry) {
    ensure_log_dir();
    char path[256];
    log_path_for(entry->planet_info.seed, path);
    FILE *f = fopen(path, "w");
    if(!f) return;
    
    // Write planet info
    fprintf(f, "PLANET_ID %s\n", entry->planet_info.id);
    fprintf(f, "SEED 0x%08X\n", (u32)entry->planet_info.seed);
    fprintf(f, "BIOME %s\n", entry->planet_info.biome);
    fprintf(f, "TEMPERATURE %.2f\n", entry->planet_info.temperature);
    fprintf(f, "TERRAIN_VARIANCE %.3f\n", entry->planet_info.terrain_variance);
    fprintf(f, "CREATURE_COUNT %d\n", entry->planet_info.creature_count);
    fprintf(f, "STYLE %d\n", (i32)entry->planet_info.style);
    fprintf(f, "POSITION %.2f %.2f\n", entry->planet_info.x, entry->planet_info.y);
    fprintf(f, "CHUNK %d %d\n", entry->planet_info.chunk_x, entry->planet_info.chunk_y);
    fprintf(f, "VISIT_COUNT %d\n", entry->visit_count);
    fprintf(f, "HAS_SNAPSHOT %d\n", entry->has_snapshot ? 1 : 0);
    
    // Write visual snapshot if available
    if(entry->has_snapshot) {
        fprintf(f, "SNAPSHOT_BEGIN\n");
        for(i32 y = 0; y < PLANET_SNAPSHOT_SIZE; y++) {
            for(i32 x = 0; x < PLANET_SNAPSHOT_SIZE; x++) {
                const SnapshotCell *cell = &entry->visual[y][x];
                fprintf(f, "%c %d %d %d\n", cell->ch, cell->r, cell->g, cell->b);
            }
        }
        fprintf(f, "SNAPSHOT_END\n");
    }
    
    fclose(f);
}

bool load_planet_log(u32 planet_seed, PlanetLogEntry *out) {
    char path[256];
    log_path_for(planet_seed, path);
    FILE *f = fopen(path, "r");
    if(!f) return false;
    
    char line[256];
    bool reading_snapshot = false;
    i32 snapshot_idx = 0;
    
    // Initialize entry
    memset(out, 0, sizeof(PlanetLogEntry));
    out->planet_info.in_use = false;
    
    while(fgets(line, sizeof(line), f)) {
        if(reading_snapshot) {
            if(strncmp(line, "SNAPSHOT_END", 12) == 0) {
                reading_snapshot = false;
                continue;
            }
            
            // Parse snapshot cell
            if(snapshot_idx < PLANET_SNAPSHOT_SIZE * PLANET_SNAPSHOT_SIZE) {
                i32 y = snapshot_idx / PLANET_SNAPSHOT_SIZE;
                i32 x = snapshot_idx % PLANET_SNAPSHOT_SIZE;
                char ch;
                i32 r, g, b;
                if(sscanf(line, "%c %d %d %d", &ch, &r, &g, &b) == 4) {
                    out->visual[y][x].ch = ch;
                    out->visual[y][x].r = (u8)r;
                    out->visual[y][x].g = (u8)g;
                    out->visual[y][x].b = (u8)b;
                }
                snapshot_idx++;
            }
        } else {
            if(strncmp(line, "PLANET_ID", 9) == 0) {
                sscanf(line, "PLANET_ID %31s", out->planet_info.id);
            } else if(strncmp(line, "SEED", 4) == 0) {
                u32 seed;
                sscanf(line, "SEED 0x%08X", &seed);
                out->planet_info.seed = seed;
            } else if(strncmp(line, "BIOME", 5) == 0) {
                sscanf(line, "BIOME %15s", out->planet_info.biome);
            } else if(strncmp(line, "TEMPERATURE", 11) == 0) {
                sscanf(line, "TEMPERATURE %f", &out->planet_info.temperature);
            } else if(strncmp(line, "TERRAIN_VARIANCE", 16) == 0) {
                sscanf(line, "TERRAIN_VARIANCE %f", &out->planet_info.terrain_variance);
            } else if(strncmp(line, "CREATURE_COUNT", 14) == 0) {
                sscanf(line, "CREATURE_COUNT %d", &out->planet_info.creature_count);
            } else if(strncmp(line, "STYLE", 5) == 0) {
                i32 style;
                sscanf(line, "STYLE %d", &style);
                out->planet_info.style = (PlanetStyle)style;
            } else if(strncmp(line, "POSITION", 8) == 0) {
                sscanf(line, "POSITION %f %f", &out->planet_info.x, &out->planet_info.y);
            } else if(strncmp(line, "CHUNK", 5) == 0) {
                sscanf(line, "CHUNK %d %d", &out->planet_info.chunk_x, &out->planet_info.chunk_y);
            } else if(strncmp(line, "VISIT_COUNT", 11) == 0) {
                sscanf(line, "VISIT_COUNT %d", &out->visit_count);
            } else if(strncmp(line, "HAS_SNAPSHOT", 12) == 0) {
                i32 has_snapshot;
                sscanf(line, "HAS_SNAPSHOT %d", &has_snapshot);
                out->has_snapshot = (has_snapshot != 0);
            } else if(strncmp(line, "SNAPSHOT_BEGIN", 14) == 0) {
                reading_snapshot = true;
                snapshot_idx = 0;
            }
        }
    }
    
    fclose(f);
    return true;
}

i32 load_all_planet_logs(PlanetLogEntry *entries, i32 max_entries) {
    ensure_log_dir();
    
    // This is a simple implementation - in a real system you'd want to
    // scan the directory for .log files. For now, we'll just return 0
    // since we don't have a cross-platform directory scanning solution
    // but the disk storage still works for individual planet logs.
    (void)entries;      // Suppress unused parameter warning
    (void)max_entries;  // Suppress unused parameter warning
    return 0;
}
