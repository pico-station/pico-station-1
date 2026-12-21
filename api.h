#pragma once
#include <stdint.h>

#define GAME_BASE   0x20040000u	// ram begins at 0x20000000, the extra 0x40000 offset is hex for 256KB
#define GAME_MAGIC  0x454D4147u   /* bytes in the file read "GAME" */
#define API_VERSION 1u

/* What the console gives the game. Only ever append fields. */
typedef struct {
	uint32_t version;
	void (*print)(const char *s);
} api_t;

/* What the game gives the console. Sits at byte 0 of game.bin. */
typedef struct {
	uint32_t magic;
	uint32_t api_version;
	void (*init)(const api_t *api);
	void (*update)(void);
} game_header_t;
