#include "joystick.h"

#include "../libs/engine/engine.h"

#include <stddef.h>

#ifdef BUILD_PC
    #include "../pc/keys/keys.h"
#else
    #include "pico/stdlib.h"
    #include "../pico/buttons/buttons.h"
#endif

#define CENTER_DEBOUNCE_MS 50
#define CENTER_DEFAULT_HOLD_MS 1000

// The directions are normal buttons, so the button code handles those.
// The center has no pin: the joystick is centered when none of the directions are active.
static joystick_function_t center_functions[3]; // one for each joystick_direction_event_t
static uint32_t center_hold_threshold_ms = CENTER_DEFAULT_HOLD_MS;
static uint32_t pins_changed_at_ms = 0; // last time the pins changed between centered and not centered
static bool previous_pins_centered = true;    // what the pins said last time, can still be bouncing
static bool center_is_active = true;   // the debounced state
static bool center_hold_fired = false;

static void call_center(joystick_direction_event_t event) {
    if (center_functions[event] != NULL) center_functions[event]();
}

static bool are_pins_centered() {
    #ifdef BUILD_PC
        return true; // the PC version has no keys for the joystick yet
    #else
        // The pins are pulled up, so a pin is high when its direction is not active
        return gpio_get(JOYSTICK_PIN_UP) && gpio_get(JOYSTICK_PIN_DOWN)
            && gpio_get(JOYSTICK_PIN_RIGHT) && gpio_get(JOYSTICK_PIN_LEFT);
    #endif
}

void joystick_restart_center_hold() {
    pins_changed_at_ms = get_time_milliseconds();
    center_hold_fired = false;
}

void joystick_update() {
    const uint32_t current_time_ms = get_time_milliseconds();
    const bool pins_centered = are_pins_centered();

    if (pins_centered != previous_pins_centered) {
        previous_pins_centered = pins_centered;
        pins_changed_at_ms = current_time_ms;
    }
    if (current_time_ms - pins_changed_at_ms < CENTER_DEBOUNCE_MS) return;

    if (pins_centered != center_is_active) {
        center_is_active = pins_centered;
        center_hold_fired = false;
        call_center(pins_centered ? JOYSTICK_PRESSED : JOYSTICK_RELEASED);
    }

    if (center_is_active && !center_hold_fired && current_time_ms - pins_changed_at_ms > center_hold_threshold_ms) {
        center_hold_fired = true;
        call_center(JOYSTICK_HELD);
    }
}

void joystick_register(uint8_t up_pin, uint8_t down_pin, uint8_t right_pin, uint8_t left_pin) {
    button_register(up_pin);
    button_register(down_pin);
    button_register(right_pin);
    button_register(left_pin);
}

static bool validate_joystick_event(joystick_direction_event_t event) {
    switch(event) {
        case JOYSTICK_RELEASED:
        case JOYSTICK_PRESSED:
        case JOYSTICK_HELD:
            return true;
        default:
            return false;
    }
}

static bool validate_joystick_direction(joystick_direction_t direction) {
    switch(direction) {
        case JOYSTICK_CENTER:
        case JOYSTICK_UP:
        case JOYSTICK_RIGHT:
        case JOYSTICK_DOWN:
        case JOYSTICK_LEFT:
            return true;
        default:
            return false;
    }
}

// Only for the 4 real directions, the center has no pin
static joystick_pins_t get_joystick_pin_from_direction(joystick_direction_t direction) {
        switch(direction) {
        case JOYSTICK_UP:
            return JOYSTICK_PIN_UP;
        case JOYSTICK_RIGHT:
            return JOYSTICK_PIN_RIGHT;
        case JOYSTICK_DOWN:
            return JOYSTICK_PIN_DOWN;
        case JOYSTICK_LEFT:
            return JOYSTICK_PIN_LEFT;
        default:
            return 0;
    }
}

static callback_events get_button_event(joystick_direction_event_t event) {
    switch(event) {
        case JOYSTICK_RELEASED:
            return ON_UP;
        case JOYSTICK_PRESSED:
            return ON_DOWN;
        case JOYSTICK_HELD:
            return ON_HOLD;
        default:
            return BUTTON_EVENT_COUNT;
    }
}

bool register_joystick_callback(joystick_direction_event_t event, joystick_direction_t direction, joystick_function_t function) {
    if(!validate_joystick_direction(direction))
        return false;
    if(!validate_joystick_event(event))
        return false;

    if(direction == JOYSTICK_CENTER) {
        center_functions[event] = function;
    } else {
        button_set_callback(get_joystick_pin_from_direction(direction), get_button_event(event), function);
    }

    return true;
}

bool set_joystick_hold_callback_threshold(joystick_direction_t direction, uint32_t time_ms) {
    if(!validate_joystick_direction(direction))
        return false;

    if(direction == JOYSTICK_CENTER) {
        center_hold_threshold_ms = time_ms;
    } else {
        button_set_hold_threshold(get_joystick_pin_from_direction(direction), time_ms);
    }

    return true;
}
