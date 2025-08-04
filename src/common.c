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
    f64 memory_mb = 0.0;
    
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
                i32 memory_kb;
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
u32 xorshift32(u32 *s){ 
    u32 x=*s; 
    x^=x<<13; 
    x^=x>>17; 
    x^=x<<5; 
    return *s=x; 
}

u32 fnv1a32(const void *data, size_t len){
    const u8 *p=(const u8*)data; 
    u32 h=0x811c9dc5U;
    for(size_t i=0;i<len;++i){ 
        h^=p[i]; 
        h*=0x01000193U; 
    } 
    return h;
}

u32 rand32(void){ 
    return (u32)rand() ^ ((u32)rand() << 16); 
}
