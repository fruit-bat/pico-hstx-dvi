// Copyright (c) 2024 fruit-bat.

// Snow falling: big six armed flakes, turning slowly as they drift down
// in front of everything, and small ones further off, behind the reindeer.
// A breeze comes and goes, and how heavily it snows can be changed.
#pragma once

#include "pico/stdlib.h"

#ifdef __cplusplus
extern "C" {
#endif

#define XM_SNOW_LEVELS 5

void xm_snow_init(void);
// Moves every flake on a frame
void xm_snow_move(uint32_t frame);
// The big flakes, in front of the reindeer, and the small ones behind
void xm_snow_draw_near(void);
void xm_snow_draw_far(void);

// From 0, a few flakes, to XM_SNOW_LEVELS - 1, a blizzard
void xm_snow_set_level(uint32_t level);
uint32_t xm_snow_level(void);

#ifdef __cplusplus
}
#endif
