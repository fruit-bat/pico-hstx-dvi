// Copyright (c) 2024 fruit-bat.
#pragma once

#include "pico/stdlib.h"
#include "game_input.h"

#ifdef __cplusplus
extern "C" {
#endif

#define XM_INP_BIT_L 1     // the carol before
#define XM_INP_BIT_R 2     // the next carol
#define XM_INP_BIT_U 4     // more snow
#define XM_INP_BIT_D 8     // less snow
#define XM_INP_BIT_A 16    // the next carol
#define XM_INP_BIT_B 32    // shows the carol's name again
#define XM_INP_BIT_START 64 // music off and on: on a pad only

// Left, right, up, down, A and B on consecutive GPIOs from here
#ifndef XM_INP_GPIO_START
#define XM_INP_GPIO_START 2
#endif
#define XM_INP_GPIO_COUNT 6
// And start, from a pad
#define XM_INP_PAD_COUNT 7

#define XM_INP_PAD_MAP { GAME_PAD_LEFT, GAME_PAD_RIGHT, GAME_PAD_UP, GAME_PAD_DOWN, GAME_PAD_A, GAME_PAD_B, \
	GAME_PAD_START }

#ifdef __cplusplus
}
#endif
