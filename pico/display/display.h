#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <hardware/spi.h>

typedef enum {
    DISPLAY_ROTATION_0,     // portrait
    DISPLAY_ROTATION_90,    // landscape
    DISPLAY_ROTATION_180,   // portrait, upside down
    DISPLAY_ROTATION_270,   // landscape, the other way
    DISPLAY_ROTATION_COUNT
} display_rotation;

struct display_config {
    uint32_t spi_baudrate;
    spi_inst_t *spi_instance;

    display_rotation rotation;

    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t cs_pin;
    int8_t dc_pin; // A screen like RA8875 doesn't have this pin assign -1 when using this even though I won't write the code of it right now.
    uint8_t rst_pin;
    uint8_t bl_pin;
    int8_t wait_pin; // Not on our ST7796S screen but other screens have it. Assign it as -1
};

void display_init(const struct display_config *cfg);

uint16_t display_width(void);
uint16_t display_height(void);

uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b);

void display_fill(uint16_t color);
void display_fill_rect(uint16_t x_start, uint16_t y_start, uint16_t x_end, uint16_t y_end, uint16_t color);

bool display_get_power_status(void);
void display_set_power(bool on);