#include <stdio.h>

#ifndef BUILD_PC
    #include "buttons/buttons.h"
    #include "pico/stdlib.h"
    #include "hardware/sync.h"
    #include "sd_card/sd.h"

    #define BTN_PIN 10
#else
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

        button_register(BTN_PIN);
        button_set_hold_threshold(BTN_PIN, 1000);
        button_set_callback(BTN_PIN, ON_HOLD, on_hold);
        button_set_callback(BTN_PIN, ON_UP, on_up);
        button_set_callback(BTN_PIN, ON_DOWN, on_down);

        const game_header_t* game = nullptr;
        while (true) {
            buttons_update();

            if (card_inserted() && game == nullptr)
            {
                game = load_game();
                game->init(get_engine());
            }

            if (game != nullptr) game->update();
            sleep_ms(10);

            tight_loop_contents();
        }
    #endif
}