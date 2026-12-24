#include "../libs/engine/engine.h"

#include <stdarg.h>
#include <stdio.h>

static const api_t engine = {
    #define ENGINE(return_type, name, args) \
            .name = name,

    #include "../libs/engine/engine.def"

    #undef ENGINE
};

const api_t* get_engine()
{
    return &engine;
}

// ================================================================================
// TODO: Implement these
bool engine_initialize(void) { return true; }
void engine_run_launcher(const game_t* const* games, uint8_t game_count) {}
void engine_run_game(const game_t* game) {}
void engine_exit_game(void) {}
void scene_set(const scene_t* scene) {}
void scene_push(const scene_t* scene) {}
void scene_pop(void) {}
const scene_t* scene_get_current(void) { return NULL; }
void graphics_clear_screen(color_t color) {}
void graphics_draw_filled_rectangle(int16_t x, int16_t y, int16_t width, int16_t height, color_t color) {}
void graphics_draw_rectangle_outline(int16_t x, int16_t y, int16_t width, int16_t height, color_t color) {}
void graphics_draw_text(int16_t x, int16_t y, const char* text, color_t color, uint8_t scale) {}
void graphics_draw_number(int16_t x, int16_t y, int32_t number, color_t color, uint8_t scale) {}
int16_t graphics_get_text_width(const char* text, uint8_t scale) { return 0; }
joystick_direction_t input_get_joystick_direction(void) { return JOYSTICK_CENTER; }
bool input_joystick_direction_changed(void) { return false; }
int8_t input_get_joystick_x(void) { return 0; }
int8_t input_get_joystick_y(void) { return 0; }
bool input_is_button_held(button_t button) { return false; }
bool input_was_button_pressed(button_t button) { return false; }
bool input_was_button_released(button_t button) { return false; }
game_object_t* object_spawn(const object_type_t* type, float x, float y) { return NULL; }
void object_destroy(game_object_t* object) {}
void objects_destroy_all(void) {}
void objects_update_all(rectangle_t play_area) {}
void objects_draw_all(void) {}
bool objects_are_overlapping(const game_object_t* first_object, const game_object_t* second_object) { return false; }
game_object_t* object_find_first(const object_type_t* type) { return NULL; }
int object_count(const object_type_t* type) { return 0; }
int menu_update(menu_t* menu) { return MENU_NOTHING_CHOSEN; }
void menu_draw(const menu_t* menu) {}
uint32_t engine_get_time_milliseconds(void) { return 0; }
uint32_t engine_get_random_number(uint32_t maximum) { return 0; }
// ================================================================================

void engine_log(const char* format, ...)
{
    va_list args;
    va_start(args, format);

    vprintf(format, args);

    va_end(args);
}
