// Copyright (c) 2024 fruit-bat.

// The carols, played one after another. See xm_sound_data.c for the music,
// which tools/make_carols.py writes.
#pragma once

#include "game_sound.h"
#include "hstx_dvi_sprite.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "xm_carols.h"

// After the display has started
void xm_sound_init(void);
// The carol's name, for the screen
const char* xm_carol_name(uint32_t c);

// Waits for the next frame, and moves the music on a frame
static inline void xm_wait_for_frame(void) {
	hstx_dvi_sprite_wait_for_frame();
	game_sound_frame();
}

#ifdef __cplusplus
}
#endif
