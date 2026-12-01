// Copyright (c) 2024 fruit-bat.

// Drawing pictures from simple shapes, at the start, into a grid of
// characters, one a colour, '.' being see through, for xm_art_make.
#pragma once

#include "pico/stdlib.h"
#include "xm_art.h"

#ifdef __cplusplus
extern "C" {
#endif

#define XM_CANVAS_MAX_W 128
#define XM_CANVAS_MAX_H 96

typedef struct {
	int32_t w, h;
	char c[XM_CANVAS_MAX_H][XM_CANVAS_MAX_W + 1];
} XmCanvas_t;

void xm_canvas_clear(XmCanvas_t* cv, int32_t w, int32_t h);
void xm_canvas_plot(XmCanvas_t* cv, int32_t x, int32_t y, char c);
// Whether something is drawn there
bool xm_canvas_drawn(const XmCanvas_t* cv, int32_t x, int32_t y);
void xm_canvas_ellipse(XmCanvas_t* cv, float cx, float cy, float rx, float ry, char c);
// Only over what is drawn already, for markings
void xm_canvas_mark_ellipse(XmCanvas_t* cv, float cx, float cy, float rx, float ry, char c);
// A line from a to b, r0 thick at a narrowing to r1 at b, with round ends
void xm_canvas_limb(XmCanvas_t* cv, float ax, float ay, float bx, float by, float r0, float r1, char c);
// Each character of key is the colour in the same place in colours
void xm_canvas_art(const XmCanvas_t* cv, XmArt_t* a, const char* key, const hstx_dvi_pixel_t* colours, uint32_t scale);

#ifdef __cplusplus
}
#endif
