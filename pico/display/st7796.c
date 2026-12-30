#include "display.h"
#include "st7796_regs.h"
#include <hardware/gpio.h>
#include <pico/time.h>

static const uint8_t DISPLAY_ROTATION_TABLE[DISPLAY_ROTATION_COUNT] = {
    [DISPLAY_ROTATION_0] = ST7796_MADCTL_MX | ST7796_MADCTL_BGR,   // portrait
    [DISPLAY_ROTATION_90] = ST7796_MADCTL_MV | ST7796_MADCTL_BGR,  // landscape
    [DISPLAY_ROTATION_180] = ST7796_MADCTL_MY | ST7796_MADCTL_BGR, // portrait, upside down
    [DISPLAY_ROTATION_270] = ST7796_MADCTL_MY | ST7796_MADCTL_MX | ST7796_MADCTL_MV |
                             ST7796_MADCTL_BGR, // landscape, the other way
};

static struct display_config display_config;
static bool display_status = false;

static bool is_portrait(void) { return (DISPLAY_ROTATION_TABLE[display_config.rotation] & ST7796_MADCTL_MV) == 0; }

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
}

static void display_init_pixel_config(void) {
    uint8_t pixel_format = 0x55; // 16 bits per pixel (RGB565) green is one bigger because our eyes
                                 // are more sensitive to it.
    lcd_cmd(ST7796_COLMOD, &pixel_format, 1);

    uint8_t madctl = DISPLAY_ROTATION_TABLE[display_config.rotation];
    lcd_cmd(ST7796_MADCTL, &madctl, 1);
}

static void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    uint8_t cols[4] = {x0 >> 8, x0 & 0xFF, x1 >> 8, x1 & 0xFF};
    lcd_cmd(ST7796_CASET, cols, 4);

    uint8_t rows[4] = {y0 >> 8, y0 & 0xFF, y1 >> 8, y1 & 0xFF};
    lcd_cmd(ST7796_RASET, rows, 4);
}

static bool is_out_of_bounds(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    bool is_x_valid = x0 < display_width() && x1 < display_width() && x0 <= x1;
    bool is_y_valid = y0 < display_height() && y1 < display_height() && y0 <= y1;

    return !(is_x_valid && is_y_valid);
}

static bool is_valid_rotation(display_rotation rotation) {
    return rotation < DISPLAY_ROTATION_COUNT;
}

void display_fill_rect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color) {
    if (is_out_of_bounds(x0, y0, x1, y1))
        panic("One of the coordinates is out of bounds!");

    lcd_set_window(x0, y0, x1, y1);

    uint16_t width = x1 - x0 + 1;
    uint16_t height = y1 - y0 + 1;

    static uint8_t row[ST7796_HEIGHT * 2];
    for (int x = 0; x < width; x++) {
        row[x * 2] = color >> 8;
        row[x * 2 + 1] = color & 0xFF;
    }

    gpio_put(display_config.cs_pin, 0);
    gpio_put(display_config.dc_pin, 0);

    uint8_t cmd = ST7796_RAMWR;
    spi_write_blocking(display_config.spi_instance, &cmd, 1);
    gpio_put(display_config.dc_pin, 1);

    for (int y = 0; y < height; y++) {
        spi_write_blocking(display_config.spi_instance, row, width * 2);
    }

    gpio_put(display_config.cs_pin, 1);
}

void display_fill(uint16_t color) {
    display_fill_rect(0, 0, display_width() - 1, display_height() - 1, color);
}

uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    const uint8_t colors[] = {r, g, b};
    static const uint8_t colors_bit_count[] = {5, 6, 5};

    uint16_t result = 0;
    uint8_t bit_place = 16; // There are 16 bits in the result
    for (int i = 0; i < 3; i++) {
        uint8_t cut_color = colors[i] >> (8 - colors_bit_count[i]);
        bit_place -= colors_bit_count[i];
        result |= cut_color << bit_place;
    }

    return result;
}

bool display_get_power_status(void) { return display_status; }

uint16_t display_width(void) {
    if (is_portrait())
        return ST7796_WIDTH;

    return ST7796_HEIGHT;
}

uint16_t display_height(void) {
    if (is_portrait())
        return ST7796_HEIGHT;

    return ST7796_WIDTH;
}

void display_init(const struct display_config *cfg) {
    if (cfg->dc_pin == -1)
        panic("dc_pin can't be -1 on the ST7796!");

    display_config = *cfg;

    if (!is_valid_rotation(display_config.rotation))
        panic("invalid display rotation");

    display_initialise_pins();

    hardware_reset();
    software_reset();

    display_init_pixel_config();
    display_set_power(true);
}

void display_set_power(bool on) {
    if (on) {
        lcd_cmd(ST7796_SLPOUT, NULL, 0);

        sleep_ms(120);
        lcd_cmd(ST7796_DISPON, NULL, 0);
    } else {
        lcd_cmd(ST7796_DISPOFF, NULL, 0);

        sleep_ms(120);
        lcd_cmd(ST7796_SLPIN, NULL, 0);
    }

    gpio_put(display_config.bl_pin, on);
    display_status = on;
}
