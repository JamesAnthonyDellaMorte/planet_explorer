#include "common.h"
#include <stdlib.h>

// -------------- RNG / Hash --------------
uint64_t xorshift64(uint64_t *s){ 
    uint64_t x=*s; 
    x^=x>>12; 
    x^=x<<25; 
    x^=x>>27; 
    return *s=x; 
}

uint64_t fnv1a64(const void *data, size_t len){
    const uint8_t *p=(const uint8_t*)data; 
    uint64_t h=0xcbf29ce484222325ULL;
    for(size_t i=0;i<len;++i){ 
        h^=p[i]; 
        h*=0x100000001b3ULL; 
    } 
    return h;
}

uint64_t rand64(void){ 
    return ((uint64_t)rand()<<32) ^ (uint64_t)rand(); 
}
