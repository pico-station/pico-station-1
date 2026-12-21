#include "sd.h"

#include <stdio.h>
#include "ff.h"
#include "tf_card.h"
#include "hardware/gpio.h"
#include "../engine/engine.h"
#include "hardware/sync.h"
#include "pico/time.h"

#define CD_PIN          6
#define GAME_FILE       "game.bin"
#define GAME_MAX_SIZE   (256u * 1024u)  // Half the ram of the pi pico 2W
#define FRAME_US        16000
#define DEBOUNCE_MS     50000

static bool stable = false;
static bool last_raw = false;
static absolute_time_t since;
static const pico_fatfs_spi_config_t config = {
    .spi_inst = spi0,
    .clk_slow = CLK_SLOW_DEFAULT,
    .clk_fast = 1 * MHZ,
    .pin_miso = PIN_SPI0_MISO_DEFAULT,
    .pin_cs   = PIN_SPI0_CS_DEFAULT,
    .pin_sck  = PIN_SPI0_SCK_DEFAULT,
    .pin_mosi = PIN_SPI0_MOSI_DEFAULT,
    .pullup   = true
};

static void init_card_detect()
{
    gpio_init(CD_PIN);
    gpio_set_dir(CD_PIN, GPIO_IN);
    gpio_pull_up(CD_PIN); // Doesn't technically work, but if the pullup issue gets fixed by raspberry pi it'll work

}

bool initialize_reader()
{
    init_card_detect();
    if (!pico_fatfs_set_config(&config)) {
        fprintf(stderr, "spi config failed\n");
        return false;
    }

    return true;
}

bool card_inserted()
{
    const bool raw = !gpio_get(CD_PIN);

    if (raw != last_raw) {
        last_raw = raw;
        since = get_absolute_time();
    } else if (raw != stable && absolute_time_diff_us(since, get_absolute_time()) > 50000) {
        stable = raw;
    }

    return stable;
}

/**
 * Loads the game to flash
 *
 * @return game_header_t* if successful, null otherwise.
 */
const game_header_t *load_game()
{
    if (!card_inserted()) return nullptr;

    FATFS fs;
    FIL f;
    UINT br;

    FRESULT fr = f_mount(&fs, "", 1);
    if (fr != FR_OK) {
        fprintf(stderr, "f_mount failed: %d\n", fr);
        return nullptr;
    }

    const game_header_t *result = nullptr;

    fr = f_open(&f, GAME_FILE, FA_READ);
    if (fr != FR_OK) {
        fprintf(stderr, "f_open failed: %d\n", fr);
    } else {
        const uint32_t size = (uint32_t)f_size(&f);
        if (size < sizeof(game_header_t) || size > GAME_MAX_SIZE) {
            fprintf(stderr, "bad game size: %lu\n", (unsigned long)size);
        } else {
            fr = f_read(&f, (void *)GAME_BASE, size, &br);
            if (fr != FR_OK || br != size) {
                fprintf(stderr, "f_read failed: %d\n", fr);
            } else {
                __dsb();    // sync data after copying to flash, not 100% sure this is neccesary since f_read should be sync but still.
                __isb();    // sync instruction set after copying to flash, not 100% sure this is neccesary since f_read should be sync but still.
                const auto h = (const game_header_t *)GAME_BASE;
                if (h->magic != GAME_MAGIC ||
                    !h->init || !h->update)
                    fprintf(stderr, "bad game header\n");
                else
                    result = h;
            }
        }
        f_close(&f);
    }

    f_mount(nullptr, "", 0);    // unmount so the next insert does a fresh disk init
    return result;
}
