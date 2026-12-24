#include <hardware/sync.h>
#include <pico/types.h>
#include "pico/stdlib.h"
#include "buttons.h"

// Not using the build in one because the pico 2 returns 48 and not 30. 
// If we were using the pico 1 I would've used it.
#define NUM_MAX_GPIOS 30 
static struct button_instance_t buttons[NUM_MAX_GPIOS];

static void call_callback(const callback_events event, const struct button_instance_t *button) {
    if(button->functions[event] != NULL) button->functions[event]();
}

static bool is_bouncing(const uint32_t now, const struct button_instance_t *button) {
    return now - button->last_edge_ms < button->debounce_delay_ms;
}

static bool should_fire_hold(const uint32_t now, const struct button_instance_t *button, const bool is_down) {
    const bool is_holding = is_down && button->held_since != 0;
    const bool threshold_reached = now - button->held_since > button->hold_threshold_ms;

    return is_holding && threshold_reached;
}

static void panic_if_event_invalid(const callback_events event) {
    if(event >= BUTTON_EVENT_COUNT || (int) event < 0) panic("bad event %u", event);
}

static void panic_if_pin_invalid(uint gpio_pin) {
    if(gpio_pin >= NUM_MAX_GPIOS) panic("bad pin %u", gpio_pin);
    if(!buttons[gpio_pin].is_initialised) panic("pin not registered %u", gpio_pin);
}

static uint32_t create_mask(void) {
    uint32_t mask = 0;
    for(size_t gpio_index = 0; gpio_index < NUM_MAX_GPIOS; gpio_index++) {
        const struct button_instance_t *button = &buttons[gpio_index];
        if(!button->is_initialised) continue;

        mask |= (1u << gpio_index);
    }

    return mask;
}

static void buttons_handle(void) {
    for(size_t gpio_index = 0; gpio_index < NUM_MAX_GPIOS; gpio_index++) {
        struct button_instance_t *button = &buttons[gpio_index];
        if(!button->is_initialised) continue;

        const uint32_t events = gpio_get_irq_event_mask(gpio_index);
        if (events == 0) continue; 

        gpio_acknowledge_irq(gpio_index, events);
        button->last_edge_ms = to_ms_since_boot(get_absolute_time());
    }
}

void buttons_update(void) {
    for(size_t gpio_index = 0; gpio_index < NUM_MAX_GPIOS; gpio_index++) {
        struct button_instance_t *button = &buttons[gpio_index];
        if(!button->is_initialised) continue;

        const uint32_t now = to_ms_since_boot(get_absolute_time());
        if (is_bouncing(now, button)) continue;

        const bool is_down = !gpio_get(gpio_index);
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

void button_set_debounce_ms(const uint gpio_pin, const uint delay) {
    panic_if_pin_invalid(gpio_pin);
    buttons[gpio_pin].debounce_delay_ms = delay;
}

void button_set_callback(const uint gpio_pin, const callback_events event, const button_function_t func) {
    panic_if_pin_invalid(gpio_pin);
    panic_if_event_invalid(event);
    buttons[gpio_pin].functions[event] = func;
}

void button_set_hold_threshold(const uint gpio_pin, const uint threshold_ms) {
    panic_if_pin_invalid(gpio_pin);
    buttons[gpio_pin].hold_threshold_ms = threshold_ms;
}

void button_register(const uint gpio_pin) {
    if(gpio_pin >= NUM_MAX_GPIOS) panic("bad pin %u", gpio_pin);
    if(buttons[gpio_pin].is_initialised) panic("pin already registered %u", gpio_pin);

    gpio_init(gpio_pin);
    gpio_set_dir(gpio_pin, GPIO_IN);
    gpio_pull_up(gpio_pin);

    const uint32_t mask = create_mask(); // This created a bitmask and holy shit that's a cool way of doing that
    const uint32_t interrupt_status = save_and_disable_interrupts();
    if(mask != 0) gpio_remove_raw_irq_handler_masked(mask, buttons_handle);

    gpio_add_raw_irq_handler_masked(mask | (1u << gpio_pin), buttons_handle);
    restore_interrupts_from_disabled(interrupt_status);
    
    buttons[gpio_pin] = (struct button_instance_t){
        .last_edge_ms = to_ms_since_boot(get_absolute_time()),
        .held_since = 0,
        .hold_threshold_ms = 1000,
        .debounce_delay_ms = 50,
        .last_state = !gpio_get(gpio_pin),
        .is_initialised = true
    };
    
    irq_set_enabled(IO_IRQ_BANK0, true);
    gpio_set_irq_enabled(gpio_pin, GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE, true);
}