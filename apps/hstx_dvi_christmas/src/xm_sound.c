// Copyright (c) 2024 fruit-bat.

// See xm_sound.h.

#include "xm_sound.h"

extern const SeqTune_t xm_carol_data[XM_CAROLS];

extern const char* const xm_carol_names[XM_CAROLS];

// No sound effects, only the carols
const GameSounds_t game_sounds = { NULL, 0, xm_carol_data, XM_CAROLS, xm_carol_names };

void xm_sound_init(void) {
	game_sound_init(&game_sounds);
}

const char* xm_carol_name(uint32_t c) {
	return c < XM_CAROLS ? xm_carol_names[c] : "";
}
