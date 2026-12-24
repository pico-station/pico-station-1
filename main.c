#include <stdio.h>
#include <stdlib.h>
#include "libs/engine/engine_types.h"

#ifndef BUILD_PC
    #include "buttons/buttons.h"
    #include "pico/stdlib.h"
    #include "hardware/sync.h"
    #include "sd_card/sd.h"
#else
    #include "keys/keys.h"
    #include <SDL3/SDL.h>

    static void sleep_ms(const int milliseconds) {
        SDL_Delay(milliseconds);
    }

    static void poll_events(void) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) exit(0);
        }
    }
#endif

void on_hold(void) {
    printf("You are holding the button!\n");
}

void on_up(void) {
    printf("The button went up!\n");
}

void on_down(void) {
    printf("The button went down!\n");
}

int main(void) {
    printf("Hello World!\n");
    #ifndef BUILD_PC
        stdio_init_all();
        initialize_reader();
    #else
        SDL_Window *window;
        SDL_Renderer *renderer;

        if (!SDL_Init(SDL_INIT_VIDEO) || !SDL_CreateWindowAndRenderer("PicoStation", 640, 480, 0, &window, &renderer)) {
            SDL_Log("SDL: %s", SDL_GetError());
            abort();
        }

        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
    #endif

    button_register(BUTTON_GREEN);
    button_set_hold_threshold(BUTTON_GREEN, 1000);
    button_set_callback(BUTTON_GREEN, ON_HOLD, on_hold);
    button_set_callback(BUTTON_GREEN, ON_UP, on_up);
    button_set_callback(BUTTON_GREEN, ON_DOWN, on_down);

    #ifndef BUILD_PC
        const game_header_t* game = nullptr;
    #endif

    while (true) {
        #ifdef BUILD_PC
                poll_events();
        #endif
        buttons_update();

        #ifndef BUILD_PC
            if (card_inserted() && game == nullptr)
            {
                game = load_game();
                game->init(get_engine());
            }

            if (game != nullptr) game->update();
        #endif
        sleep_ms(10);
    }
}