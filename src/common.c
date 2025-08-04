#include "common.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#ifdef __APPLE__
#include <mach/mach.h>
#include <mach/task.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

// -------------- System Info --------------
void get_memory_usage(char *buffer, size_t buffer_size) {
    double memory_mb = 0.0;
    
#ifdef __APPLE__
    // macOS memory usage
    struct task_basic_info info;
    mach_msg_type_number_t size = TASK_BASIC_INFO_COUNT;
    
    if (task_info(mach_task_self(), TASK_BASIC_INFO, (task_info_t)&info, &size) == KERN_SUCCESS) {
        memory_mb = info.resident_size / (1024.0 * 1024.0);
    }
#elif defined(__linux__)
    // Linux memory usage
    FILE *fp = fopen("/proc/self/status", "r");
    if (fp) {
        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            if (strncmp(line, "VmRSS:", 6) == 0) {
                int memory_kb;
                if (sscanf(line, "VmRSS: %d kB", &memory_kb) == 1) {
                    memory_mb = memory_kb / 1024.0;
                }
                break;
            }
        }
        fclose(fp);
    }
#else
    // Unsupported platform
    memory_mb = 0.0;
#endif
    
    if (memory_mb > 0) {
        snprintf(buffer, buffer_size, "RAM: %.1fMB", memory_mb);
    } else {
        snprintf(buffer, buffer_size, "RAM: N/A");
    }
}

// -------------- RNG / Hash --------------
u64 xorshift64(u64 *s){ 
    u64 x=*s; 
    x^=x>>12; 
    x^=x<<25; 
    x^=x>>27; 
    return *s=x; 
}

u64 fnv1a64(const void *data, size_t len){
    const uint8_t *p=(const uint8_t*)data; 
    u64 h=0xcbf29ce484222325ULL;
    for(size_t i=0;i<len;++i){ 
        h^=p[i]; 
        h*=0x100000001b3ULL; 
    } 
    return h;
}

u64 rand64(void){ 
    return ((u64)rand()<<32) ^ (u64)rand(); 
}
