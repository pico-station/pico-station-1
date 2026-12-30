#include <stdio.h>
#include <stdlib.h>
#include "libs/engine/engine.h"

#ifndef BUILD_PC
    #include "pico/buttons/buttons.h"
    #include "pico/stdlib.h"
    #include "pico/sd_card/sd.h"
#else
    #include "pc/keys/keys.h"
    #include "pc/loader/loader.h"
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

    init_engine();
    
    while (true) {
        #ifdef BUILD_PC
            poll_events();
        #endif
        buttons_update();

        engine_loop();

        sleep_ms(10);
    }
}