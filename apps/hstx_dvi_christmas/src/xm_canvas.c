// Copyright (c) 2024 fruit-bat.

// See xm_canvas.h. A pixel is in a shape if its middle is.

#include "xm_canvas.h"
#include <math.h>
#include <string.h>

static float sq(float v) { return v * v; }

void xm_canvas_clear(XmCanvas_t* cv, int32_t w, int32_t h) {
	cv->w = w < XM_CANVAS_MAX_W ? w : XM_CANVAS_MAX_W;
	cv->h = h < XM_CANVAS_MAX_H ? h : XM_CANVAS_MAX_H;
	for (int32_t y = 0; y < cv->h; ++y) {
		memset(cv->c[y], '.', cv->w);
		cv->c[y][cv->w] = 0;
	}
}

void xm_canvas_plot(XmCanvas_t* cv, int32_t x, int32_t y, char c) {
	if (x < 0 || y < 0 || x >= cv->w || y >= cv->h) return;
	cv->c[y][x] = c;
}

bool xm_canvas_drawn(const XmCanvas_t* cv, int32_t x, int32_t y) {
	return x >= 0 && y >= 0 && x < cv->w && y < cv->h && cv->c[y][x] != '.';
}

static void ellipse(XmCanvas_t* cv, float cx, float cy, float rx, float ry, char c, bool mark) {
	for (int32_t y = (int32_t)floorf(cy - ry - 1); y <= (int32_t)(cy + ry + 1); ++y) {
		for (int32_t x = (int32_t)floorf(cx - rx - 1); x <= (int32_t)(cx + rx + 1); ++x) {
			if (mark && !xm_canvas_drawn(cv, x, y)) continue;
			if (sq((x + 0.5f - cx) / rx) + sq((y + 0.5f - cy) / ry) <= 1.0f) xm_canvas_plot(cv, x, y, c);
		}
	}
}

void xm_canvas_ellipse(XmCanvas_t* cv, float cx, float cy, float rx, float ry, char c) {
	ellipse(cv, cx, cy, rx, ry, c, false);
}

void xm_canvas_mark_ellipse(XmCanvas_t* cv, float cx, float cy, float rx, float ry, char c) {
	ellipse(cv, cx, cy, rx, ry, c, true);
}

void xm_canvas_limb(XmCanvas_t* cv, float ax, float ay, float bx, float by, float r0, float r1, char c) {
	const float vx = bx - ax, vy = by - ay;
	const float l2 = vx * vx + vy * vy;
	const float rmax = r0 > r1 ? r0 : r1;
	const int32_t x0 = (int32_t)floorf(fminf(ax, bx) - rmax - 1), x1 = (int32_t)(fmaxf(ax, bx) + rmax + 1);
	const int32_t y0 = (int32_t)floorf(fminf(ay, by) - rmax - 1), y1 = (int32_t)(fmaxf(ay, by) + rmax + 1);
	for (int32_t y = y0; y <= y1; ++y) {
		for (int32_t x = x0; x <= x1; ++x) {
			const float px = x + 0.5f, py = y + 0.5f;
			float t = l2 > 0 ? ((px - ax) * vx + (py - ay) * vy) / l2 : 0;
			t = t < 0 ? 0 : t > 1 ? 1 : t;
			const float d = sqrtf(sq(px - ax - vx * t) + sq(py - ay - vy * t));
			if (d <= r0 + (r1 - r0) * t) xm_canvas_plot(cv, x, y, c);
		}
	}
}

void xm_canvas_art(const XmCanvas_t* cv, XmArt_t* a, const char* key, const hstx_dvi_pixel_t* colours, uint32_t scale) {
	const char* rows[XM_CANVAS_MAX_H];
	for (int32_t y = 0; y < cv->h; ++y) rows[y] = cv->c[y];
	xm_art_make(a, rows, cv->h, key, colours, scale, false);
}
