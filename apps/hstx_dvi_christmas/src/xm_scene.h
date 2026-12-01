// Copyright (c) 2024 fruit-bat.

// The scene behind everything: a night sky with the moon and stars, snowy
// hills with a village church, and a big decorated Christmas tree standing
// in the snow with presents round it. It is worked out once, at the start,
// into runs of colour for each row, which the renderer writes straight into
// the row, so however much is in it, it costs little to draw. The colours
// are looked up as it is drawn, so the lights, the star and the sparkles
// on the snow change by changing the colours.
#pragma once

#include "pico/stdlib.h"

#ifdef __cplusplus
extern "C" {
#endif

// Where things stand, for the other parts of the scene
#define XM_TREE_X 320
#define XM_GROUND_Y 470 // where the reindeer's feet go

// How far the tree and its star reach on each row, from l to r, or l > r
// if not at all, for things in the sky to go behind it
extern int16_t xm_tree_l[], xm_tree_r[];

void xm_scene_init(void);
// Moves the colours on a frame
void xm_scene_frame(uint32_t frame);
// Adds it as the first sprite, as it writes straight into the row and
// everything else goes over it
void xm_scene_draw(void);

// For the PC: the runs used, and the most in a row
uint32_t xm_scene_runs(void);
uint32_t xm_scene_runs_max(void);

#ifdef __cplusplus
}
#endif
