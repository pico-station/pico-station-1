#pragma once
#include <hardware/spi.h>
#include <stdint.h>

struct display_config {
    uint32_t spi_baudrate;
    spi_inst_t *spi_instance;

    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t cs_pin;
    int8_t dc_pin; // A screen like RA8875 doesn't have this pin assign -1 when using this even though I won't write the code of it right now.
    uint8_t rst_pin;
    uint8_t bl_pin;
    int8_t wait_pin; // Not on our ST7796S screen but other screens have it. Assign it as -1
};

void display_init(const struct display_config *cfg);
int display_width(void);
int display_height(void);
void display_set_window(uint16_t x_start, uint16_t y_start, uint16_t x_end, uint16_t y_end);
void display_write_pixels(void);

bool display_get_power_status(void);
void display_set_power(bool on);