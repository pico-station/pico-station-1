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

#define ENGINE_TICK_MILLISECONDS 33   /* fixed: about 30 updates per second */

/* ============================================================ lifecycle */

/* Start the hardware layer (HAL) and the engine. Call once, at the start of main().
 * Returns false if the display could not be started. */
bool engine_initialize(void);

/* Show a menu with the names of the games. Starts the chosen game, and shows the
 * list again when that game ends. Never returns. */
void engine_run_launcher(const game_t* const* games, uint8_t game_count);

/* Run one game until engine_exit_game() is called or its last scene is popped. */
void engine_run_game(const game_t* game);

/* End the running game after the current tick; back to the launcher. */
void engine_exit_game(void);

/* ============================================================ scenes
 * The scenes of a game sit on a stack. Only the top scene is updated.
 * Changes are carried out at the END of the current tick, so it is safe to call
 * these from inside an update function. */

/* Remove every scene (calling their on_exit), then start this one. */
void scene_set(const scene_t* scene);

/* Put a scene on top; the one below freezes (e.g. open the pause menu). */
void scene_push(const scene_t* scene);

/* Remove the top scene; the one below continues (e.g. close the pause menu). */
void scene_pop(void);

/* The scene on top of the stack, or NULL if there is none. */
const scene_t* scene_get_current(void);

/* ============================================================ drawing
 * Drawing goes into a buffer in RAM, not straight to the screen. The engine sends
 * the buffer to the display after all scenes are drawn. Pixels outside the
 * screen are skipped, so drawing partly off-screen is safe. */

/* Fill the whole screen with one colour. */
void graphics_clear_screen(color_t color);

/* A filled rectangle with its top-left corner at (x, y). */
void graphics_draw_filled_rectangle(int16_t x, int16_t y, int16_t width, int16_t height, color_t color);

/* The 1-pixel outline of a rectangle. */
void graphics_draw_rectangle_outline(int16_t x, int16_t y, int16_t width, int16_t height, color_t color);

/* Text with the built-in 8x8 font (font8x8.c). scale 1 = 8 px high letters,
 * 2 = 16 px, 3 = 24 px ... Only the letters are drawn, not a background. */
void graphics_draw_text(int16_t x, int16_t y, const char* text, color_t color, uint8_t scale);

/* A whole number as text, e.g. a score: graphics_draw_number(10, 10, score, COLOR_WHITE, 2). */
void graphics_draw_number(int16_t x, int16_t y, int32_t number, color_t color, uint8_t scale);

/* Width in pixels of a text, to centre it: (SCREEN_WIDTH - width) / 2. */
int16_t graphics_get_text_width(const char* text, uint8_t scale);

/* ============================================================ input
 * Read these inside an update function. "Pressed" and "released" are true for
 * exactly one tick: the tick after the change happened. */

/* The joystick direction right now (4-way: centre, up, right, down or left). */
joystick_direction_t input_get_joystick_direction(void);

/* True in the tick the joystick direction changed (good for moving one step per
 * push, like a Tetris piece or a menu highlight). */
bool input_joystick_direction_changed(void);

/* -1 when the joystick points left, +1 right, 0 otherwise. */
int8_t input_get_joystick_x(void);

/* -1 when the joystick points up, +1 down, 0 otherwise. */
int8_t input_get_joystick_y(void);

/* True while the button (or any of the buttons in the mask) is held down. */
bool input_is_button_held(button_t button);

/* True in the one tick after the button went down. */
bool input_was_button_pressed(button_t button);

/* True in the one tick after the button went up. */
bool input_was_button_released(button_t button);

/* ============================================================ game objects
 * The game spawns objects; the engine moves them, keeps them inside the play
 * area, detects collisions and calls the type's callbacks. The game decides when:
 * call objects_update_all() in the scene's update and objects_draw_all() in its
 * draw. A paused game simply stops calling objects_update_all(), so it freezes. */

/* Take a free object from the pool, with its size and colour from the type and
 * its top-left corner at (x, y). Returns NULL if all MAX_GAME_OBJECTS are in use. */
game_object_t* object_spawn(const object_type_t* type, float x, float y);

/* Remove an object. It disappears at the end of objects_update_all(), so it is
 * safe to call from inside a callback. */
void object_destroy(game_object_t* object);

/* Remove every object at once (for example in a scene's on_exit). */
void objects_destroy_all(void);

/* One tick for every object, in this order:
 *   1. on_update of every object
 *   2. move: position += velocity * (ENGINE_TICK_MILLISECONDS / 1000)
 *   3. if it went outside play_area: push it back inside, then on_edge with the
 *      edges it touched (velocity is NOT changed: the callback decides, e.g.
 *      velocity_x = -velocity_x to bounce)
 *   4. for every pair of overlapping solid objects: on_hit on both
 *   5. remove destroyed objects */
void objects_update_all(rectangle_t play_area);

/* Draw every object as a filled rectangle in its colour. */
void objects_draw_all(void);

/* True if the two objects' rectangles overlap. */
bool objects_are_overlapping(const game_object_t* first_object, const game_object_t* second_object);

/* The first object of this type, or NULL (handy for "the player"). */
game_object_t* object_find_first(const object_type_t* type);

/* How many objects of this type exist (e.g. "are all bricks gone?"). */
int object_count(const object_type_t* type);

/* ============================================================ menu
 * A simple list menu. Call menu_update in the scene's update and menu_draw in
 * its draw. Joystick up/down moves the highlight, green chooses, red is "back". */

/* Returns the index of the chosen item when green is pressed, MENU_BACK_PRESSED
 * when red is pressed, otherwise MENU_NOTHING_CHOSEN. */
int menu_update(menu_t* menu);

/* Draw the menu over the whole screen: the title on top, the items below it,
 * the selected one highlighted. */
void menu_draw(const menu_t* menu);

/* ============================================================ helpers */

/* Milliseconds since engine_initialize(). */
uint32_t engine_get_time_milliseconds(void);

/* A random number from 0 to maximum - 1 (maximum must be at least 1). */
uint32_t engine_get_random_number(uint32_t maximum);

/* A printf-style message over USB serial, for debugging: engine_log("score %d", score). */
void engine_log(const char* format, ...);

#endif
