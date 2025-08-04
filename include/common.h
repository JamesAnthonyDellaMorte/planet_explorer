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
#define MAX_ACTIONS     4096
#define MAX_PLANETS     64
#define WORLD_RADIUS    ((f32)800.0f)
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
