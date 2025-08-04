#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>


// Type aliases for cleaner code
typedef uint64_t u64;
typedef int64_t i64;
typedef uint32_t u32;
typedef int32_t i32;
typedef uint16_t u16;
typedef int16_t i16;
typedef uint8_t u8;
typedef int8_t i8;
typedef float f32;
typedef double f64;

// ---------------- Config ----------------
#define SAVE_DIR        "saves"
#define LOG_DIR         "logs"
#define MAX_ACTIONS     4096
#define MAX_CACHED_PLANETS  128              // Number of planets to keep in memory
#define CHUNK_SIZE          ((f32)1000.0f)  // Size of each spatial chunk
#define PLANETS_PER_CHUNK   4               // Average planets per chunk
#define GENERATION_RADIUS   ((f32)3000.0f)  // How far ahead to generate planets
#define MAX_CHUNKS          64              // Maximum chunks to track
#define NEAR_RADIUS     ((f32)8.0f)
#define STEP_PIXELS     ((f32)2.0f)

// SDL Display config
#define CHAR_WIDTH      10
#define CHAR_HEIGHT     20
#define SCREEN_COLS     120
#define SCREEN_ROWS     40
#define WINDOW_WIDTH    (SCREEN_COLS * CHAR_WIDTH)
#define WINDOW_HEIGHT   (SCREEN_ROWS * CHAR_HEIGHT)

// -------------- RNG / Hash --------------
u64 xorshift64(u64 *s);
u64 fnv1a64(const void *data, size_t len);
u64 rand64(void);

// -------------- System Info --------------
void get_memory_usage(char *buffer, size_t buffer_size);

#endif
