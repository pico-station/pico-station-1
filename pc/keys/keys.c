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

static SDL_Scancode to_scancode(const button_t button) {
    switch (button) {
    case BUTTON_GREEN:  return SDL_SCANCODE_K;
    case BUTTON_RED:    return SDL_SCANCODE_L;
    case BUTTON_YELLOW: return SDL_SCANCODE_J;
    case BUTTON_BLUE:   return SDL_SCANCODE_I;
    default:            return SDL_SCANCODE_UNKNOWN;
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