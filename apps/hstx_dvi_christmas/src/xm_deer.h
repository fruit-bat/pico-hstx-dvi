// Copyright (c) 2024 fruit-bat.

// A small herd of reindeer walking across the snow in front of the tree.
// When the last has gone off the side, they come back a while later.
#pragma once

#include "pico/stdlib.h"

#ifdef __cplusplus
extern "C" {
#endif

void xm_deer_init(void);
void xm_deer_move(uint32_t frame);
void xm_deer_draw(void);

#ifdef __cplusplus
}
#endif
