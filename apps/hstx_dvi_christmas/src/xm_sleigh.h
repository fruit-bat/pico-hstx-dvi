// Copyright (c) 2024 fruit-bat.

// Now and then, Father Christmas's sleigh flies across the sky, pulled by
// four galloping reindeer and leaving a trail of gold sparkles, passing
// behind the tree.
#pragma once

#include "pico/stdlib.h"

#ifdef __cplusplus
extern "C" {
#endif

void xm_sleigh_init(void);
void xm_sleigh_move(uint32_t frame);
void xm_sleigh_draw(void);
// Sends it off now, for trying it out
void xm_sleigh_go(void);
bool xm_sleigh_flying(void);

#ifdef __cplusplus
}
#endif
