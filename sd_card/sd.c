#include "sd.h"

#include "../engine/engine.h"
#include "ff.h"
#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "pico/time.h"
#include "tf_card.h"
#include <stdio.h>

#define CARD_DETECT_PIN 6
#define GAME_FILE "game.bin"
#define GAME_MAX_SIZE (256u * 1024u) // Half the ram of the pi pico 2W
#define FRAME_US 16000
#define DEBOUNCE_MS 50000

static bool stable = false;
static bool last_raw = false;
static absolute_time_t since;
static const pico_fatfs_spi_config_t config = {
	.spi_inst = spi0,
	.clk_slow = CLK_SLOW_DEFAULT,
	.clk_fast = 1 * MHZ,
	.pin_miso = PIN_SPI0_MISO_DEFAULT,
	.pin_cs = PIN_SPI0_CS_DEFAULT,
	.pin_sck = PIN_SPI0_SCK_DEFAULT,
	.pin_mosi = PIN_SPI0_MOSI_DEFAULT,
	.pullup = true
};

static void init_card_detect() {
	gpio_init(CARD_DETECT_PIN);
	gpio_set_dir(CARD_DETECT_PIN, GPIO_IN);
	gpio_pull_up(CARD_DETECT_PIN); // Doesn't technically work, but if the pullup issue gets fixed by raspberry pi it'll work
}

bool initialize_reader() {
	init_card_detect();
	if (pico_fatfs_set_config(&config)) return true;

	fprintf(stderr, "spi config failed\n");
	return false;
}

bool card_inserted() {
	const bool raw = !gpio_get(CARD_DETECT_PIN);

	if (raw != last_raw) {
		last_raw = raw;
		since = get_absolute_time();
	}
	else if (raw != stable && absolute_time_diff_us(since, get_absolute_time()) > 50000) { stable = raw; }

	return stable;
}

/**
 * Tries to mount the filesystem of the sd card
 *
 * @param fs the variable to mount the filesystem to
 * @return true if successful, false otherwise
 */
static bool try_mount(FATFS* fs) {
	const FRESULT res = f_mount(fs, "", 1);
	if (res == FR_OK) return true;

	fprintf(stderr, "f_mount failed: %d\n", res);
	return false;
}

/**
 * Tries to open the game file
 *
 * @param file becomes the pointer to the start of the game file contents
 * @return true if successful, false otherwise
 */
static bool try_open(FIL* file) {
	const FRESULT res = f_open(file, GAME_FILE, FA_READ);
	if (res == FR_OK) return true;

	fprintf(stderr, "f_open failed: %d\n", res);
	return false;
}

/**
 * Checks if the game is a valid size
 *
 * @param size the size of the game file
 * @return true if size is within expected parameters, false otherwise
 */
static bool is_game_size_valid(const uint32_t size) {
	if (size >= sizeof(game_header_t) || size <= GAME_MAX_SIZE) return true;

	fprintf(stderr, "bad game size: %lu\n", (unsigned long)size);
	return false;
}

/**
 * Reads the game into RAM
 *
 * @param file pointer to the start of the game file contents
 * @param size the size of the game file
 * @return true if loaded successfully, false otherwise
 */
static bool read_game_file(FIL* file, const uint32_t size) {
	UINT written_size;
	const FRESULT res = f_read(file, (void*)GAME_BASE, size, &written_size);

	if (res == FR_OK && written_size == size) return true;

	fprintf(stderr, "f_read failed: %d\n", res);
	return false;
}

/**
 * Check if the game header is valid
 *
 * @param game_header the game header
 * @return true if loaded successfully, false otherwise
 */
static bool is_game_header_valid(const game_header_t* game_header) {
	if (game_header->signature == GAME_SIGNATURE && game_header->init && game_header->update) return true;

	fprintf(stderr, "bad game header\n");
	return false;
}

/**
 * Loads the game to flash
 *
 * @return game_header_t* if successful, null otherwise.
 */
const game_header_t* load_game() {
	if (!card_inserted()) return nullptr;

	FATFS filesystem;
	if (!try_mount(&filesystem)) return nullptr;

	FIL file;
	if (!try_open(&file)) return nullptr;

	const auto size = (uint32_t)f_size(&file);

	if (!is_game_size_valid(size)) {
		f_close(&file);
		return nullptr;
	}

	if (!read_game_file(&file, size)) {
		f_close(&file);
		return nullptr;
	}

	__dsb(); // sync data after copying to flash, not 100% sure this is necessary since f_read should be sync but still.
	__isb(); // sync instruction set after copying to flash, not 100% sure this is necessary since f_read should be sync but still.

	const auto game_header = (const game_header_t*)GAME_BASE;
	if (!is_game_header_valid(game_header)) {
		f_close(&file);
		return nullptr;
	}

	f_close(&file);

	f_mount(nullptr, "", 0); // unmount so the next insert does a fresh disk init
	return game_header;
}
