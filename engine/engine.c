#include "../libs/engine/engine.h"

#include <stdarg.h>
#include <stdio.h>

#ifdef BUILD_PC
    #include <sys/time.h>
    #include <SDL3/SDL.h>

    static uint32_t get_rand_32() {
        return SDL_rand_bits();
    }
#else
    #include "pico/time.h"
    #include "pico/rand.h"
#endif

#include "../pico/buttons/buttons.h"

static const api_t engine = {
    #define ENGINE(return_type, name, args) \
            .name = name,

    #include "../libs/engine/engine.def"

    #undef ENGINE
};

// Temporary until we have a functioning engine that manages the game
const api_t* get_engine()
{
    return &engine;
}


bool init_engine() {
    button_register(BUTTON_A);
    button_register(BUTTON_B);
    button_register(BUTTON_X);
    button_register(BUTTON_Y);

    return true;
}

static bool validate_button_event(button_event_t event) {
    switch(event) {
        case BUTTON_RELEASED:
        case BUTTON_PRESSED:
        case BUTTON_HELD:
            return true;
        default:
            return false;
    }
}

static bool validate_button(button_t button) {
    switch(button) {
        case BUTTON_A:
        case BUTTON_B:
        case BUTTON_X:
        case BUTTON_Y:
            return true;
        default:
            return false;
    }
}

bool register_button_callback(const button_event_t event, const button_t button, const button_function_t function) {
    if(!validate_button(button))
        return false;
    if(!validate_button_event(event)) 
        return false;
    
    callback_events requested_button_event;

    switch(event) {
        case BUTTON_RELEASED:
            requested_button_event = ON_UP;
            break;
        case BUTTON_PRESSED:
            requested_button_event = ON_DOWN;
            break;
        case BUTTON_HELD:
            requested_button_event = ON_HOLD;
            break;
        default:
            return false;
    }

    if(requested_button_event == BUTTON_EVENT_COUNT)
        return false;

    button_set_callback(button, requested_button_event, function);

    return true;
}

bool set_button_hold_callback_threshold(button_t button, uint32_t time_ms) {
    if(validate_button(button)) {
        button_set_hold_threshold(button, time_ms);
    } else {
        return false;
    }

    return true;
}

uint32_t get_time_milliseconds() {
    #ifdef BUILD_PC
        struct timeval time;
        gettimeofday(&time, NULL);
        const int64_t s1 = time.tv_sec * 1000;
        const int64_t s2 = time.tv_usec / 1000;
        return s1 + s2;
    #else
        return to_ms_since_boot(get_absolute_time());
    #endif
}

uint32_t get_random_number_32(const uint32_t maximum) {
    const uint32_t range = maximum + 1;

    if (range == 0) {
        return get_rand_32();
    }

    const uint32_t threshold = -range % range;
    uint32_t random;
    do {
        random = get_rand_32();
    } while (random < threshold);

    return random % range;
}

void engine_log(const char* format, ...)
{
    va_list args;
    va_start(args, format);

    vprintf(format, args);

    va_end(args);
}

// TODO: Implement
bool register_joystick_callback(joystick_direction_event_t event, joystick_direction_t direction, joystick_function_t function) {}
bool set_joystick_hold_callback_threshold(joystick_direction_t direction, uint32_t time_ms) {}
bool can_connect_to_server(const char* ipv4_address) {}
bool connect_to_server(const char* ipv4_address) {}
bool check_game_server(const char* game_id, const char* game_version) {}
bool send_packet(const net_packet_t* packet) {}
void register_packet_callback(packet_function_t function) {}

