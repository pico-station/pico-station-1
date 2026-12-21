/* =============================================================================
 * engine_types.h: every type the simple engine and its games share.
 * Games include engine.h, which includes this file.
 *
 * Simple engine for the Pico Station 1:
 *   - screen 480 x 320, landscape, one byte per pixel (RGB332 colours)
 *   - drawing: rectangles (filled and outline) and text
 *   - input: 4-way joystick + 4 buttons, by polling (no callbacks)
 *   - scenes on a small stack (menu -> game -> pause)
 *   - fixed update rhythm of 33 ms (about 30 updates per second)
 * ============================================================================= */
#ifndef ENGINE_TYPES_H
#define ENGINE_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>     /* NULL */

/* ------------------------------------------------------------------ screen */
#define SCREEN_WIDTH   480
#define SCREEN_HEIGHT  320

/* --------------------------------------------------------------- colours
 * A colour is one byte laid out RRRGGGBB (3 bits red, 3 green, 2 blue).
 * COLOR_RGB packs normal 0..255 values into that byte. */
typedef uint8_t color_t;

#define COLOR_RGB(red, green, blue) \
    ((color_t)(((red) & 0xE0) | (((green) & 0xE0) >> 3) | ((blue) >> 6)))

#define COLOR_BLACK   COLOR_RGB(0, 0, 0)
#define COLOR_WHITE   COLOR_RGB(255, 255, 255)
#define COLOR_GREY    COLOR_RGB(128, 128, 128)
#define COLOR_RED     COLOR_RGB(255, 0, 0)
#define COLOR_GREEN   COLOR_RGB(0, 255, 0)
#define COLOR_BLUE    COLOR_RGB(0, 0, 255)
#define COLOR_YELLOW  COLOR_RGB(255, 255, 0)
#define COLOR_CYAN    COLOR_RGB(0, 255, 255)
#define COLOR_MAGENTA COLOR_RGB(255, 0, 255)
#define COLOR_ORANGE  COLOR_RGB(255, 160, 0)

/* A rectangle: top-left corner (x, y) and its size, in pixels.
 * (0, 0) is the top-left of the screen; y grows downwards. */
typedef struct {
    int16_t x;
    int16_t y;
    int16_t width;
    int16_t height;
} rectangle_t;

/* ------------------------------------------------------------------- input */

/* The joystick always works in 4-way mode: diagonals are turned into one
 * straight direction (the one that was already held, otherwise left/right). */
typedef enum {
    JOYSTICK_CENTER = 0,
    JOYSTICK_UP,
    JOYSTICK_RIGHT,
    JOYSTICK_DOWN,
    JOYSTICK_LEFT
} joystick_direction_t;

/* Buttons are bits, so several can be tested at once: BUTTON_RED | BUTTON_BLUE. */
typedef enum {
    BUTTON_RED    = 1u << 0,
    BUTTON_BLUE   = 1u << 1,
    BUTTON_YELLOW = 1u << 2,
    BUTTON_GREEN  = 1u << 3
} button_t;

#define BUTTON_ANY 0x0Fu

/* ------------------------------------------------------------------- scenes
 * A scene is one screen of a game (main menu, the game itself, pause menu ...).
 * The game writes the functions; the engine decides when to call them.
 * Every function pointer may be NULL if the scene does not need it. */
typedef struct scene {
    const char* name;                 /* for log messages */
    void (*on_enter)(void);           /* the scene was started (set or pushed) */
    void (*on_exit)(void);            /* the scene was removed (set or popped) */
    void (*update)(void);             /* once per tick (every 33 ms), top scene only */
    void (*draw)(void);               /* after the updates, to draw the scene */
    bool draw_scene_below;            /* true for an overlay such as a pause menu:
                                         the scene below is drawn first, frozen */
} scene_t;

#define MAX_SCENE_DEPTH 4             /* e.g. menu -> game -> pause -> settings */

/* -------------------------------------------------------------------- game
 * Everything the engine needs to start a game. Each game exports one. */
typedef struct {
    const char*    name;              /* shown in the launcher */
    const scene_t* first_scene;       /* usually the game's main menu */
} game_t;

/* ------------------------------------------------------------ game objects
 * Moving rectangles (paddle, ball, falling block). They come from a small pool
 * inside the engine (object_spawn). Each object points at an OBJECT TYPE: a
 * const struct with what all objects of that kind share, including CALLBACKS,
 * functions the engine calls when something happens to the object.
 * Tetris does not need objects: it uses its own grid array. */
typedef struct game_object game_object_t;

/* Which edges of the play area an object touched, as bits:
 * (EDGE_LEFT | EDGE_TOP) means it is in the top-left corner. */
typedef enum {
    EDGE_NONE   = 0,
    EDGE_LEFT   = 1u << 0,
    EDGE_RIGHT  = 1u << 1,
    EDGE_TOP    = 1u << 2,
    EDGE_BOTTOM = 1u << 3
} edge_t;

typedef struct {
    const char* name;                 /* for log messages */
    int16_t     width;                /* starting size and colour of new objects */
    int16_t     height;
    color_t     color;
    bool        is_solid;             /* takes part in collisions (on_hit) */

    /* Callbacks: every one may be NULL. */
    void (*on_update)(game_object_t* self);                          /* every tick, before moving */
    void (*on_hit)(game_object_t* self, game_object_t* other_object); /* overlaps another solid object */
    void (*on_edge)(game_object_t* self, uint8_t touched_edges);     /* touched the play area's edge (edge_t bits) */
} object_type_t;

struct game_object {
    const object_type_t* type;        /* what kind of object; NULL = free slot */
    float   position_x;               /* top-left corner, in pixels */
    float   position_y;
    float   velocity_x;               /* pixels per SECOND; the engine moves the object */
    float   velocity_y;
    int16_t width;                    /* copied from the type, may be changed */
    int16_t height;
    color_t color;                    /* copied from the type, may be changed */
    int16_t state;                    /* free for the game: lives, animation step ... */
    bool    is_marked_for_removal;    /* engine use: object_destroy() was called */
};

#define MAX_GAME_OBJECTS 32

/* -------------------------------------------------------------------- menu
 * A simple list menu the game can show inside one of its scenes.
 * Not const: selected_item_index changes while the player moves the joystick. */
typedef struct {
    const char*        title;
    const char* const* item_labels;   /* array of item_count strings */
    uint8_t            item_count;
    uint8_t            selected_item_index;
} menu_t;

/* Return values of menu_update() besides an item index. */
#define MENU_NOTHING_CHOSEN  (-1)     /* nothing happened this tick */
#define MENU_BACK_PRESSED    (-2)     /* the player pressed red */

#endif
