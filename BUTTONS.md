# Buttons

Debounced buttons with down, up and hold callbacks.

## Wiring

Connect each button between a GPIO pin and **GND**. No resistor needed, the module turns on the internal pull-up.

Use **GP numbers**, not physical pin numbers. GP15 is physical pin 20.

## Getting started

```c
#include "buttons.h"

void jump(void)  { /* ... */ }
void charge(void) { /* ... */ }

int main(void) {
    button_register(15);
    button_set_callback(15, ON_DOWN, jump);
    button_set_callback(15, ON_HOLD, charge);

    while (true) {
        buttons_update();
        // rest of your game
    }
}
```

1. `button_register(pin)` once per button.
2. `button_set_callback(pin, event, function)` for the events you care about.
3. `buttons_update()` every loop. Callbacks only fire inside this call.

## Events

| Event     | Fires when                                  |
|-----------|---------------------------------------------|
| `ON_DOWN` | button is pressed                           |
| `ON_UP`   | button is released (also after a hold)      |
| `ON_HOLD` | button is held past the threshold, once per press |

A long press gives: `ON_DOWN` → `ON_HOLD` → `ON_UP`.

## Settings

| Function                                  | Default |
|-------------------------------------------|---------|
| `button_set_hold_threshold(pin, ms)`      | 1000 ms |
| `button_set_debounce_ms(pin, ms)`         | 50 ms   |

Higher debounce means fewer false presses but more input lag.

## Things to know

- Register a pin **before** setting its callbacks or settings, or it panics.
- Registering the same pin twice panics.
- Callbacks run in the main loop, not in an interrupt, so `printf` and friends are fine.
- The module only claims its own pins' interrupts. You can still use GPIO interrupts on other pins.