#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/sync.h"
#include "ff.h"
#include "tf_card.h"
#include "api.h"

#define CD_PIN         6
#define GAME_FILE      "game.bin"
#define GAME_MAX_SIZE  (256u * 1024u)
#define FRAME_US       16000

/* ---- API handed to the game ---- */
static void con_print(const char *s) { printf("[game] %s\n", s); }
static const api_t api = { API_VERSION, con_print };

/* ---- card detect, debounced (low = card inserted) ---- */
static bool card_inserted(void)
{
    static bool stable = false, last_raw = false;
    static absolute_time_t since;

    bool raw = !gpio_get(CD_PIN);
    if (raw != last_raw) {
        last_raw = raw;
        since = get_absolute_time();
    } else if (raw != stable &&
               absolute_time_diff_us(since, get_absolute_time()) > 50000) {
        stable = raw;
    }
    return stable;
}

/* ---- mount, copy game.bin into RAM, unmount; NULL on any failure ---- */
static const game_header_t *load_game(void)
{
    FATFS fs;
    FIL f;
    UINT br;

    FRESULT fr = f_mount(&fs, "", 1);
    if (fr != FR_OK) {
        fprintf(stderr, "f_mount failed: %d\n", fr);
        return NULL;
    }

    const game_header_t *result = NULL;

    fr = f_open(&f, GAME_FILE, FA_READ);
    if (fr != FR_OK) {
        fprintf(stderr, "f_open failed: %d\n", fr);
    } else {
        uint32_t size = (uint32_t)f_size(&f);
        if (size < sizeof(game_header_t) || size > GAME_MAX_SIZE) {
            fprintf(stderr, "bad game size: %lu\n", (unsigned long)size);
        } else {
            fr = f_read(&f, (void *)GAME_BASE, size, &br);
            if (fr != FR_OK || br != size) {
                fprintf(stderr, "f_read failed: %d\n", fr);
            } else {
                __dsb();
                __isb();
                const game_header_t *h = (const game_header_t *)GAME_BASE;
                if (h->magic != GAME_MAGIC || h->api_version != API_VERSION ||
                    !h->init || !h->update)
                    fprintf(stderr, "bad game header\n");
                else
                    result = h;
            }
        }
        f_close(&f);
    }

    f_mount(NULL, "", 0);   /* unmount so the next insert does a fresh disk init */
    return result;
}

int main(void)
{
    stdio_init_all();
    while (!stdio_usb_connected()) {}   /* remove for standalone use */
    printf("Console up\n");

    gpio_init(CD_PIN);
    gpio_set_dir(CD_PIN, GPIO_IN);
    gpio_pull_up(CD_PIN);

    pico_fatfs_spi_config_t config = {
        .spi_inst = spi0,
        .clk_slow = CLK_SLOW_DEFAULT,
        .clk_fast = 1 * MHZ,
        .pin_miso = PIN_SPI0_MISO_DEFAULT,
        .pin_cs   = PIN_SPI0_CS_DEFAULT,
        .pin_sck  = PIN_SPI0_SCK_DEFAULT,
        .pin_mosi = PIN_SPI0_MOSI_DEFAULT,
        .pullup   = true
    };
    if (!pico_fatfs_set_config(&config)) {
        fprintf(stderr, "spi config failed\n");
        return 1;
    }

    const game_header_t *game = NULL;
    bool failed = false;                 /* load failed; wait for a re-insert */
    absolute_time_t next_frame = get_absolute_time();

    while (true) {
        bool present = card_inserted();

        if (!present) {
            if (game)
                printf("Card removed, game stopped\n");
            game = NULL;
            failed = false;
        } else if (!game && !failed) {
            printf("Card inserted, loading...\n");
            game = load_game();
            if (game) {
                game->init(&api);
                next_frame = get_absolute_time();
            } else {
                failed = true;
            }
        }

        if (game) {
            game->update();
            next_frame = delayed_by_us(next_frame, FRAME_US);
            sleep_until(next_frame);
        } else {
            sleep_ms(10);
        }
    }
}