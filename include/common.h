#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// ---------------- Config ----------------
#define SAVE_DIR        "saves"
#define MAX_ACTIONS     4096
#define MAX_PLANETS     64
#define WORLD_RADIUS    2000.0f
#define NEAR_RADIUS     8.0f
#define STEP_PIXELS     2.0f

// SDL Display config
#define CHAR_WIDTH      10
#define CHAR_HEIGHT     20
#define SCREEN_COLS     120
#define SCREEN_ROWS     40
#define WINDOW_WIDTH    (SCREEN_COLS * CHAR_WIDTH)
#define WINDOW_HEIGHT   (SCREEN_ROWS * CHAR_HEIGHT)

// -------------- RNG / Hash --------------
uint64_t xorshift64(uint64_t *s);
uint64_t fnv1a64(const void *data, size_t len);
uint64_t rand64(void);

#endif
