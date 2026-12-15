#include <pico/types.h>

typedef void (*button_function_t)(void);

typedef enum {
    ON_UP,
    ON_DOWN,
    ON_HOLD,
    BUTTON_EVENT_COUNT // Should always be last
} callback_events;

struct button_instance_t {
    button_function_t functions[3];

    uint32_t hold_threshold_ms;
    uint32_t debounce_delay_ms;

    volatile uint32_t last_edge_ms;
    volatile uint32_t held_since;

    volatile bool last_state;
    bool is_initialised;
};

/**
 * \brief Processes all registered buttons and fires their callbacks. Call every loop.
 */
void buttons_update(void);

/**
 * \brief Registers a GPIO pin as a button (input, pull-up, wired to GND).
 * \param gpio_pin GPIO pin. Panics if invalid or already registered.
 */
void button_register(uint gpio_pin);

/**
 * \brief Sets the callback for one event of a button. NULL removes it.
 * \param gpio_pin Registered pin. Panics if not registered.
 * \param event ON_DOWN, ON_UP or ON_HOLD. Panics if invalid.
 * \param func Function to call, or NULL.
 */
void button_set_callback(uint gpio_pin, callback_events event, button_function_t func);

/**
 * \brief Sets how long a button must be held before ON_HOLD fires (default 1000 ms).
 * \param gpio_pin Registered pin. Panics if not registered.
 * \param threshold_ms Hold time in milliseconds.
 */
void button_set_hold_threshold(uint gpio_pin, uint threshold_ms);

/**
 * \brief Sets how long the pin must be stable before a change counts (default 50 ms).
 * \param gpio_pin Registered pin. Panics if not registered.
 * \param delay Debounce time in milliseconds.
 */
void button_set_debounce_ms(uint gpio_pin, uint delay);