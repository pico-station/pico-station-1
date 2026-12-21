/* =============================================================================
 * engine_internal.h: functions the engine's own .c files share. Games never
 * include this file and never call these; the game loop does.
 * ============================================================================= */
#ifndef ENGINE_INTERNAL_H
#define ENGINE_INTERNAL_H

#include "engine.h"
#include "hal.h"

/* ---- graphics.c ---- */

/* Clear the screen buffer to black. Called once by engine_initialize(). */
void graphics_initialize(void);

/* Send the screen buffer to the display through the HAL, converting every
 * pixel from RGB332 (1 byte) to RGB565 (2 bytes). Called by the game loop
 * once per frame, after all scenes are drawn. */
void graphics_present(void);

/* ---- input.c ---- */

/* Start the HAL's input. Called once by engine_initialize(). */
void input_initialize(void);

/* Read the buttons and joystick from the HAL, turn the joystick into 4-way, and
 * work out what was pressed/released since the last tick. Called by the game
 * loop at the start of every tick, before the top scene's update. */
void input_update(void);

/* ---- objects.c ---- */

/* Free every slot of the object pool right away. Called when a game starts and ends. */
void objects_clear_pool(void);

/* ---- scene.c ---- */

/* Carry out the scene_set/push/pop calls made during this tick, in order.
 * Called by the game loop at the end of every tick. */
void scene_apply_pending_changes(void);

/* Call update() of the top scene. */
void scene_update_top(void);

/* Draw the visible scenes from the bottom up (see draw_scene_below). */
void scene_draw_all(void);

/* Number of scenes on the stack; 0 means the game has ended. */
uint8_t scene_get_depth(void);

/* Remove every scene now, calling their on_exit. Used when a game ends. */
void scene_remove_all(void);

#endif
