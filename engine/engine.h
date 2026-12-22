/* =============================================================================
 * engine.h: the ONE header games include. Every function a game may call.
 *
 * Rules for games:
 *   - never touch hardware; only use these functions
 *   - draw only inside a scene's draw function
 *   - read input and change the game inside a scene's update function
 *
 * One tick = ENGINE_TICK_MILLISECONDS. The engine calls the top scene's update
 * once per tick, then draws, then sends the picture to the display.
 * ============================================================================= */
#ifndef ENGINE_H
#define ENGINE_H

#include "engine_types.h"

#define ENGINE_TICK_MILLISECONDS    33              /* fixed: about 30 updates per second */
#define GAME_BASE                   0x20040000u     // ram begins at 0x20000000, the extra 0x40000 offset is hex for 256KB
#define GAME_SIGNATURE              0x454D4147u     // bytes in the file read "GAME"

typedef struct {
    #define ENGINE(return_type, name, args) \
            return_type (*name) args;

    #include "engine.def"

    #undef ENGINE
} api_t;

typedef struct {
    uint32_t signature;
    void (*init)(const api_t *api);
    void (*update)();
} game_header_t;

#define ENGINE(return_type, name, args) \
    return_type name args;

#include "engine.def"

#undef ENGINE

const api_t* get_engine();

#endif