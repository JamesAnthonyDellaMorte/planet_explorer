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
    
    fprintf(f,"SEED 0x%016llX\n",(unsigned long long)p->seed);
    for(int i=0;i<d->count;i++){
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
            int v=-1;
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
