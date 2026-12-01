// Copyright (c) 2024 fruit-bat.

// See xm_art.h.

#include "xm_art.h"
#include "game_render.h"
#include "xm_scene.h"
#include <string.h>
#include <stdio.h>

// Room for all the game's pictures
#define XM_ART_RUN_POOL 20480
#define XM_ART_ROW_POOL 6400

static XmRun_t _runs[XM_ART_RUN_POOL];
static uint16_t _rows[XM_ART_ROW_POOL];
static uint32_t _runs_used = 0;
static uint32_t _rows_used = 0;

// Only the renderer, on the other core, uses this
static SpriteSpan_t _spans[XM_ART_MAX_RUNS];

void xm_art_make(XmArt_t* a, const char* const* rows, uint32_t h, const char* key,
	const hstx_dvi_pixel_t* pixels, uint32_t scale, bool flip) {
	if (h > XM_ART_MAX_H) h = XM_ART_MAX_H;
	a->scale = scale < 1 ? 1 : scale > 8 ? 8 : scale;
	a->h = h;
	a->w = 0;
	if (_rows_used + h + 1 > XM_ART_ROW_POOL) {
		printf("xm_art: out of rows\n");
		a->h = 0;
		a->row = _rows;
		a->run = _runs;
		return;
	}
	uint16_t* row = &_rows[_rows_used];
	_rows_used += h + 1;
	XmRun_t* run = &_runs[_runs_used];
	uint32_t n = 0;
	for (uint32_t r = 0; r < h; ++r) {
		row[r] = n;
		const char* s = rows[flip ? h - 1 - r : r];
		const uint32_t len = strlen(s);
		if (len > a->w) a->w = len > 255 ? 255 : len;
		uint32_t in_row = 0;
		for (uint32_t x = 0; x < len && x < 255; ) {
			const char* k = strchr(key, s[x]);
			if (!s[x] || !k) {
				++x;
				continue;
			}
			uint32_t e = x + 1;
			while (e < len && e < 255 && s[e] == s[x]) ++e;
			if (in_row < XM_ART_MAX_RUNS && _runs_used + n < XM_ART_RUN_POOL) {
				run[n].x0 = x;
				run[n].x1 = e;
				run[n].p = pixels[k - key];
				++n;
				++in_row;
			}
			x = e;
		}
	}
	row[h] = n;
	_runs_used += n;
	if (_runs_used >= XM_ART_RUN_POOL) printf("xm_art: out of runs\n");
	a->row = row;
	a->run = run;
}

// d1 is the picture, d2 the flash colour plus one, or 0 for none
static void __not_in_flash_func(art_renderer)(
	const void* d1,
	const void* d2,
	hstx_dvi_row_t* r,
	const int32_t x,
	const int32_t row,
	const SpriteId spriteId
) {
	const XmArt_t* a = (const XmArt_t*)d1;
	const uint32_t sc = a->scale;
	const uint32_t sr = (uint32_t)row / sc;
	if (sr >= a->h) return;
	const uint32_t i0 = a->row[sr], i1 = a->row[sr + 1];
	if (i0 == i1) return;
	const uint32_t flash = (uint32_t)(uintptr_t)d2;
	uint32_t n = 0;
	for (uint32_t i = i0; i < i1; ++i) {
		const XmRun_t* u = &a->run[i];
		_spans[n].x0 = (int16_t)(x + u->x0 * sc);
		_spans[n].x1 = (int16_t)(x + u->x1 * sc);
		_spans[n].p = flash ? (hstx_dvi_pixel_t)(flash - 1) : u->p;
		++n;
	}
	sprite_render_spans(r, _spans, n, spriteId);
}

void __not_in_flash_func(xm_art_draw)(const XmArt_t* a, int32_t sx, int32_t sy) {
	game_spr_add(sx, sy, xm_art_w(a), xm_art_h(a), (void*)a, NULL, art_renderer);
}

void __not_in_flash_func(xm_art_draw_flash)(const XmArt_t* a, int32_t sx, int32_t sy, hstx_dvi_pixel_t flash) {
	game_spr_add(sx, sy, xm_art_w(a), xm_art_h(a), (void*)a, (void*)(uintptr_t)(flash + 1u), art_renderer);
}

// d1 is the width, d2 the colour
static void __not_in_flash_func(rect_renderer)(
	const void* d1,
	const void* d2,
	hstx_dvi_row_t* r,
	const int32_t x,
	const int32_t row,
	const SpriteId spriteId
) {
	sprite_render_span(r, x, x + (int32_t)(uintptr_t)d1, (hstx_dvi_pixel_t)(uintptr_t)d2, spriteId);
}

void __not_in_flash_func(xm_spr_rect)(int32_t x, int32_t y, uint32_t w, uint32_t h, hstx_dvi_pixel_t p) {
	if (!w || !h) return;
	game_spr_add(x, y, w, h, (void*)(uintptr_t)w, (void*)(uintptr_t)p, rect_renderer);
}

void xm_art_report(void) {
	printf("xm_art: %u of %u runs, %u of %u rows\n", (unsigned)_runs_used, XM_ART_RUN_POOL, (unsigned)_rows_used, XM_ART_ROW_POOL);
}

// Behind the tree: a span cut where the tree is on its row
static __force_inline void span_behind(hstx_dvi_row_t* r, int32_t x0, int32_t x1, int32_t y, hstx_dvi_pixel_t p, SpriteId id) {
	const int32_t l = xm_tree_l[y], rt = xm_tree_r[y] + 1;
	if (l >= rt || x1 <= l || x0 >= rt) {
		sprite_render_span(r, x0, x1, p, id);
		return;
	}
	if (x0 < l) sprite_render_span(r, x0, l, p, id);
	if (x1 > rt) sprite_render_span(r, rt, x1, p, id);
}

// d1 is the picture, d2 its y on the screen
static void __not_in_flash_func(behind_renderer)(
	const void* d1,
	const void* d2,
	hstx_dvi_row_t* r,
	const int32_t x,
	const int32_t row,
	const SpriteId spriteId
) {
	const XmArt_t* a = (const XmArt_t*)d1;
	const int32_t y = (int32_t)(intptr_t)d2 + row;
	if (y < 0 || y >= GAME_SCREEN_H) return;
	const uint32_t sc = a->scale;
	const uint32_t sr = (uint32_t)row / sc;
	if (sr >= a->h) return;
	for (uint32_t i = a->row[sr]; i < a->row[sr + 1]; ++i) {
		const XmRun_t* u = &a->run[i];
		span_behind(r, x + u->x0 * (int32_t)sc, x + u->x1 * (int32_t)sc, y, u->p, spriteId);
	}
}

void __not_in_flash_func(xm_art_draw_behind)(const XmArt_t* a, int32_t sx, int32_t sy) {
	game_spr_add(sx, sy, xm_art_w(a), xm_art_h(a), (void*)a, (void*)(intptr_t)sy, behind_renderer);
}

// d1 is the line, which stays put until drawn
static void __not_in_flash_func(line_renderer)(
	const void* d1,
	const void* d2,
	hstx_dvi_row_t* r,
	const int32_t x,
	const int32_t row,
	const SpriteId spriteId
) {
	const XmLine_t* l = (const XmLine_t*)d1;
	const int32_t y = l->y0 + row;
	if (y < 0 || y >= GAME_SCREEN_H) return;
	const int32_t dx = l->x1 - l->x0, dy = l->y1 - l->y0;
	int32_t a, b;
	if (dy == 0) {
		a = 0;
		b = dx;
	}
	else {
		// The part of the line within half a row of this one
		a = (dx * (2 * row - 1)) / (2 * dy);
		b = (dx * (2 * row + 1)) / (2 * dy);
		if (a > b) { const int32_t t = a; a = b; b = t; }
		const int32_t lo = dx < 0 ? dx : 0, hi = dx < 0 ? 0 : dx;
		a = a < lo ? lo : a;
		b = b > hi ? hi : b;
	}
	span_behind(r, l->x0 + a, l->x0 + b + 1, y, l->p, spriteId);
}

void xm_line_draw(XmLine_t* l) {
	// Top to bottom
	if (l->y1 < l->y0) {
		int32_t t = l->x0; l->x0 = l->x1; l->x1 = t;
		t = l->y0; l->y0 = l->y1; l->y1 = t;
	}
	const int32_t x = l->x0 < l->x1 ? l->x0 : l->x1;
	const int32_t w = (l->x0 < l->x1 ? l->x1 - l->x0 : l->x0 - l->x1) + 1;
	game_spr_add(x, l->y0, w, l->y1 - l->y0 + 1, l, NULL, line_renderer);
}
