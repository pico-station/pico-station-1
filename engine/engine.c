#include "../libs/engine/engine.h"
#include "joystick.h"

#include "../pico/sd_card/sd.h"

#include <stdarg.h>
#include <stdio.h>

#ifdef BUILD_PC
    #include <sys/time.h>
    #include <SDL3/SDL.h>

    static uint32_t get_rand_32() {
        return SDL_rand_bits();
    }
#else
    #include "hardware/watchdog.h"
    #include "pico/stdlib.h"
    #include "pico/time.h"
    #include "pico/rand.h"
    #include "../pico/buttons/buttons.h"
#endif

static const api_t engine = {
    #define ENGINE(return_type, name, args) \
            .name = name,

    #include "../libs/engine/engine.def"

    #undef ENGINE
};

bool init_engine() {
    initialize_reader();
    
    button_register(BUTTON_B);
    button_register(BUTTON_X);
    button_register(BUTTON_Y);
    button_register(BUTTON_A);

    joystick_register(JOYSTICK_PIN_UP, JOYSTICK_PIN_DOWN, JOYSTICK_PIN_RIGHT, JOYSTICK_PIN_LEFT);

    return true;
}

const game_header_t* game = nullptr;

static void end_game() {
    game = nullptr;

    #ifndef BUILD_PC
        // The buttons still hold callbacks that point into the game, restarting clears them all
        stdio_flush();
        watchdog_reboot(0, 0, 0);
        while (true) tight_loop_contents(); // This while true loop makes sure that nothing can make the reboot wait
    #endif
}

void engine_loop() {
    if (card_inserted() && game == nullptr)
    {
        game = load_game();
        if (game != nullptr) {
            joystick_restart_center_hold();
            game->init(&engine);
        }
    } else if (!card_inserted() && game != nullptr) {
        // end the game and leave the game if multiplayer
        printf("ended the game!\n");
        end_game();
    }

    if (game != nullptr) {
        joystick_update();
        game->update();
    }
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
        case BUTTON_Y:
        case BUTTON_X:
        case BUTTON_B:
        case BUTTON_A:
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

bool can_connect_to_server(const char* ipv4_address) {
    return true;
}

bool connect_to_server(const char* ipv4_address) {
    return true;
}

bool check_game_server(const char* game_id, const char* game_version) {
    return true;
}

bool send_packet(const net_packet_t* packet) {
    return true;
}

void register_packet_callback(packet_function_t function) {
    return;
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

