#include <stdlib.h>
#include <SDL3/SDL.h>
#include "keys.h"

static void panic(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    SDL_LogMessageV(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_CRITICAL, fmt, args);
    va_end(args);
    abort();
}

static struct button_instance_t buttons[SDL_SCANCODE_COUNT];
static const button_t* joystick_direction = nullptr;

static SDL_Scancode to_scancode(const button_t button) {
    switch (button) {
        case BUTTON_A:      return SDL_SCANCODE_K;
        case BUTTON_B:      return SDL_SCANCODE_L;
        case BUTTON_X:      return SDL_SCANCODE_J;
        case BUTTON_Y:      return SDL_SCANCODE_I;
        case BUTTON_DOWN:   return SDL_SCANCODE_S;
        case BUTTON_RIGHT:  return SDL_SCANCODE_D;
        case BUTTON_LEFT:   return SDL_SCANCODE_A;
        case BUTTON_UP:     return SDL_SCANCODE_W;
        default:            return SDL_SCANCODE_UNKNOWN;
    }
}

static const button_t* from_scancode(const SDL_Scancode code) {
    switch (code) {
        case SDL_SCANCODE_K:    return &(button_t){ BUTTON_A };
        case SDL_SCANCODE_L:    return &(button_t){ BUTTON_B };
        case SDL_SCANCODE_J:    return &(button_t){ BUTTON_X };
        case SDL_SCANCODE_I:    return &(button_t){ BUTTON_Y };
        case SDL_SCANCODE_S:    return &(button_t){ BUTTON_DOWN };
        case SDL_SCANCODE_D:    return &(button_t){ BUTTON_RIGHT };
        case SDL_SCANCODE_A:    return &(button_t){ BUTTON_LEFT };
        case SDL_SCANCODE_W:    return &(button_t){ BUTTON_UP };
        default:                return nullptr;
    }
}

static void call_callback(const callback_events event, const struct button_instance_t *button) {
    if(button->functions[event] != NULL) button->functions[event]();
}

static bool should_fire_hold(const uint32_t now, const struct button_instance_t *button, const bool is_down) {
    const bool is_holding = is_down && button->held_since != 0;
    const bool threshold_reached = now - button->held_since > button->hold_threshold_ms;

    return is_holding && threshold_reached;
}

static void panic_if_event_invalid(const callback_events event) {
    if(event >= BUTTON_EVENT_COUNT || (int) event < 0) panic("bad event %d", (int) event);
}

static void panic_if_key_invalid(const unsigned key) {
    if(key >= SDL_SCANCODE_COUNT) panic("bad key %u", key);
    if(!buttons[key].is_initialised) panic("key not registered %u", key);
}

void buttons_update(void) {
    const bool *keys = SDL_GetKeyboardState(nullptr);
    const uint32_t now = (uint32_t) SDL_GetTicks();

    for(size_t key = 0; key < SDL_SCANCODE_COUNT; key++) {
        const button_t* button_enum = from_scancode(key);
        struct button_instance_t *button = &buttons[key];
        if(!button->is_initialised) continue;

        const bool is_down = keys[key];
        if(should_fire_hold(now, button, is_down)) {
            call_callback(ON_HOLD, button);
            button->held_since = 0;
        }

        if(button->last_state == is_down) continue;
        button->last_state = is_down;

        if(is_down) {
            call_callback(ON_DOWN, button);
            button->held_since = now;
        } else {
            call_callback(ON_UP, button);
            button->held_since = 0;
        }

        if (button_enum != nullptr) {
            if (*button_enum == BUTTON_UP || *button_enum == BUTTON_DOWN || *button_enum == BUTTON_LEFT || *button_enum == BUTTON_RIGHT) {
                if (is_down) joystick_direction = button_enum;
                else joystick_direction = nullptr;
            }
        }
    }
}

// Keyboards are already debounced, kept so shared code still compiles
void button_set_debounce_ms(const button_t button, const uint32_t delay) {
    const SDL_Scancode key = to_scancode(button);
    panic_if_key_invalid(key);
    (void) delay;
}

void button_set_callback(const button_t button, const callback_events event, const button_function_t func) {
    const SDL_Scancode key = to_scancode(button);
    panic_if_key_invalid(key);
    panic_if_event_invalid(event);
    buttons[key].functions[event] = func;
}

void button_set_hold_threshold(const button_t button, const uint32_t threshold_ms) {
    const SDL_Scancode key = to_scancode(button);
    panic_if_key_invalid(key);
    buttons[key].hold_threshold_ms = threshold_ms;
}

bool joystick_centered() {
    return joystick_direction == nullptr;
}

void button_register(const button_t button) {
    const SDL_Scancode key = to_scancode(button);
    if(key >= SDL_SCANCODE_COUNT) panic("bad key %u", (unsigned) key);
    if(buttons[key].is_initialised) panic("key already registered %u", (unsigned) key);

    buttons[key] = (struct button_instance_t){
        .held_since = 0,
        .hold_threshold_ms = 1000,
        .last_state = SDL_GetKeyboardState(nullptr)[key],
        .is_initialised = true
    };
}