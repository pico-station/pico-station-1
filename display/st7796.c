#include <hardware/gpio.h>
#include <pico/time.h>
#include "st7796_regs.h"
#include "display.h"

static struct display_config display_config;
static bool display_status = false;

static void display_initialise_pins(void) {
    spi_init(display_config.spi_instance, display_config.spi_baudrate);
    gpio_set_function(display_config.sck_pin, GPIO_FUNC_SPI);
    gpio_set_function(display_config.mosi_pin, GPIO_FUNC_SPI);

    const uint8_t plain_pins[] = {display_config.cs_pin, display_config.dc_pin,
                                  display_config.rst_pin, display_config.bl_pin};
    for (size_t i = 0; i < 4; i++) {
        gpio_init(plain_pins[i]);
        gpio_set_dir(plain_pins[i], GPIO_OUT);
        gpio_put(plain_pins[i], 1);
    }
}

static void lcd_cmd(uint8_t cmd, const uint8_t *data, size_t len) {
    gpio_put(display_config.cs_pin, 0); // "hey screen, I'm talking to you"

    gpio_put(display_config.dc_pin, 0); // command incoming
    spi_write_blocking(display_config.spi_instance, &cmd, 1);

    if (len > 0) {
        gpio_put(display_config.dc_pin, 1); // data incoming
        spi_write_blocking(display_config.spi_instance, data, len);
    }

    gpio_put(display_config.cs_pin, 1); // "I'm not talking to you anymore"
}

static void hardware_reset(void) {
    gpio_put(display_config.rst_pin, 0);
    sleep_ms(10);

    gpio_put(display_config.rst_pin, 1);
    sleep_ms(120);
}

static void software_reset(void) {
    lcd_cmd(ST7796_SWRESET, NULL, 0);
    sleep_ms(120); // datasheet: wait 120 ms after reset

    lcd_cmd(ST7796_SLPOUT, NULL, 0);
    sleep_ms(120); // datasheet: wait 120 ms after sleep out
}

static void display_init_pixel_config(void) {
    uint8_t pixel_format = 0x55; // 16 bits per pixel (RGB565) green is one bigger because our eyes
                                 // are more sensitive to it.
    lcd_cmd(ST7796_COLMOD, &pixel_format, 1);

    uint8_t madctl = DISPLAY_ROTATION_90;
    lcd_cmd(ST7796_MADCTL, &madctl, 1);
}

void display_init(const struct display_config *cfg) {
    if(cfg->dc_pin == -1) {
        panic("dc_pin can't be -1 on the ST7796!");
        return;
    }

    display_config = *cfg;
    display_initialise_pins();

    hardware_reset();
    software_reset();

    display_init_pixel_config();
}

void display_set_power(bool on) {
    lcd_cmd(on ? ST7796_DISPON : ST7796_DISPOFF, NULL, 0);
    lcd_cmd(on ? ST7796_SLPOUT: ST7796_SLPIN, NULL, 0);
    gpio_put(display_config.bl_pin, on);

    display_status = on;
}

bool display_get_power_status(void) { return display_status; }