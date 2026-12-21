#include <stdio.h>
#include "buttons.h"
#include "pico/stdlib.h"
#include "hardware/sync.h"

#define BTN_PIN 15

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
    stdio_init_all();

    button_register(BTN_PIN);
    button_set_hold_threshold(BTN_PIN, 1000);
    button_set_callback(BTN_PIN, ON_HOLD, on_hold);
    button_set_callback(BTN_PIN, ON_UP, on_up);
    button_set_callback(BTN_PIN, ON_DOWN, on_down);

    while (true) {
        buttons_update();
        tight_loop_contents();
    }
}