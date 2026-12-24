#include "loader.h"

#include <SDL3/SDL.h>
#include "stdio.h"

#ifdef _WIN32
	static const char *game_path = "./game.dll";
#else
	static const char *game_path = "./game.so";
#endif

// Kept so shared code still compiles
bool initialize_reader() {
	return true;
}

bool card_inserted() {
	SDL_PathInfo info;
	return SDL_GetPathInfo(game_path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static bool load_object(SDL_SharedObject** object) {
	*object = SDL_LoadObject(game_path);
	if (*object != NULL)  return true;

	fprintf(stderr, "failed to load game\n");
	return false;
}

static bool is_game_header_valid(const game_header_t* game_header) {
	if (game_header && game_header->signature == GAME_SIGNATURE && game_header->init && game_header->update) return true;

	fprintf(stderr, "bad game header\n");
	SDL_Log("no header: %s", SDL_GetError());
	return false;
}

const game_header_t *load_game() {
	if (!card_inserted()) return nullptr;

	SDL_SharedObject *lib = nullptr;
	if (!load_object(&lib)) return nullptr;

	const auto game_header = (const game_header_t *) SDL_LoadFunction(lib, "header");
	if (!is_game_header_valid(game_header)) {
		SDL_UnloadObject(lib);
		return nullptr;
	}

	return game_header;
}