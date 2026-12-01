// Copyright (c) 2024 fruit-bat.

// See xm_snow.h. Each big flake is drawn at the start, from lines, at
// several turns through a sixth of a circle, after which it looks the same
// again, so turning it is just showing the next picture.

#include "xm_snow.h"
#include "xm_art.h"
#include "xm_scene.h"
#include "game_render.h"
#include "game_util.h"
#include <math.h>
#include <string.h>

// Turns drawn through a sixth of a circle, 2.5 degrees apart, so the arms'
// tips move about a pixel at a time
#define ROTS 24

typedef struct {
	float r;       // arm length
	float thick;   // line width
	float centre;  // the middle: a disc, or a hexagon if hollow
	bool hollow;
	uint8_t nb;    // pairs of side branches on each arm
	float pos[3];  // where along the arm they come off
	float len[3];  // and how long, as parts of the arm
} Design_t;

static const Design_t _designs[] = {
	{ 10, 1.0f, 2.0f, false, 1, { 0.55f }, { 0.40f } },
	{ 13, 1.1f, 3.5f, true,  2, { 0.45f, 0.72f }, { 0.36f, 0.24f } },
	{ 16, 1.3f, 3.0f, false, 2, { 0.50f, 0.78f }, { 0.40f, 0.26f } },
	{ 19, 1.3f, 5.0f, true,  3, { 0.38f, 0.60f, 0.82f }, { 0.28f, 0.36f, 0.20f } },
	{ 22, 1.5f, 4.0f, false, 2, { 0.42f, 0.70f }, { 0.46f, 0.32f } },
};
#define DESIGNS (sizeof(_designs) / sizeof(_designs[0]))
#define CANVAS 48

static XmArt_t _flake[DESIGNS][ROTS];
static XmArt_t _dot[3];

typedef struct {
	int32_t x, y;     // the middle, in GAME_FP fixed point
	int32_t vy;
	uint16_t land;    // where it settles on the snow and goes
	uint8_t design;
	int32_t turn;     // in 256ths of a picture
	int16_t spin;     // added to turn every frame, either way
	uint8_t sway;     // how far it drifts from side to side
	uint8_t phase;
} Flake_t;

#define NEAR_MAX 20
#define FAR_MAX 72
static Flake_t _near[NEAR_MAX];
static Flake_t _far[FAR_MAX];

static const uint8_t _near_n[XM_SNOW_LEVELS] = { 4, 8, 12, 16, 20 };
static const uint8_t _far_n[XM_SNOW_LEVELS] = { 12, 26, 42, 58, 72 };
static uint32_t _level = 3;
static int32_t _wind = 0;
static uint32_t _frame = 0;

// How far a point is from a line
static float seg_dist(float px, float py, float ax, float ay, float bx, float by) {
	const float vx = bx - ax, vy = by - ay;
	const float l2 = vx * vx + vy * vy;
	float t = l2 > 0 ? ((px - ax) * vx + (py - ay) * vy) / l2 : 0;
	t = t < 0 ? 0 : t > 1 ? 1 : t;
	const float dx = px - (ax + vx * t), dy = py - (ay + vy * t);
	return sqrtf(dx * dx + dy * dy);
}

#define SEGS_MAX 64
typedef struct { float ax, ay, bx, by; } Seg_t;

static void make_flake(XmArt_t* a, const Design_t* d, float turn) {
	Seg_t segs[SEGS_MAX];
	uint32_t n = 0;
	for (uint32_t k = 0; k < 6; ++k) {
		const float ang = turn + k * (float)M_PI / 3.0f;
		const float cx = cosf(ang), cy = sinf(ang);
		segs[n++] = (Seg_t){ 0, 0, d->r * cx, d->r * cy };
		for (uint32_t b = 0; b < d->nb; ++b) {
			const float bx = d->pos[b] * d->r * cx, by = d->pos[b] * d->r * cy;
			for (int32_t side = -1; side <= 1; side += 2) {
				const float ba = ang + side * (float)M_PI / 3.0f;
				const float l = d->len[b] * d->r;
				segs[n++] = (Seg_t){ bx, by, bx + l * cosf(ba), by + l * sinf(ba) };
			}
		}
		if (d->hollow) {
			// A side of the hexagon in the middle
			const float a0 = ang + (float)M_PI / 6.0f, a1 = a0 + (float)M_PI / 3.0f;
			segs[n++] = (Seg_t){ d->centre * cosf(a0), d->centre * sinf(a0), d->centre * cosf(a1), d->centre * sinf(a1) };
		}
	}
	static char rows[CANVAS][CANVAS + 1];
	const char* ptrs[CANVAS];
	const int32_t size = (int32_t)(d->r * 2) + 3;
	const float mid = size / 2;
	const float t = d->thick * 0.5f + 0.25f;
	for (int32_t y = 0; y < size; ++y) {
		for (int32_t x = 0; x < size; ++x) {
			const float px = x - mid, py = y - mid;
			bool on = !d->hollow && px * px + py * py <= d->centre * d->centre;
			for (uint32_t i = 0; !on && i < n; ++i) {
				on = seg_dist(px, py, segs[i].ax, segs[i].ay, segs[i].bx, segs[i].by) <= t;
			}
			rows[y][x] = on ? 'w' : '.';
		}
		rows[y][size] = 0;
		ptrs[y] = rows[y];
	}
	static const hstx_dvi_pixel_t white[1] = { 0xff };
	xm_art_make(a, ptrs, size, "w", white, 1, false);
}

static void respawn(Flake_t* f, bool near, bool anywhere) {
	const int32_t r = near ? (int32_t)_designs[f->design].r : 2;
	f->x = GAME_PX((int32_t)(game_rand() % (GAME_SCREEN_W + 80)) - 40);
	f->y = anywhere ? GAME_PX((int32_t)(game_rand() % 440)) : GAME_PX(-r - 2 - (int32_t)(game_rand() % 60));
	f->phase = game_rand();
	f->turn = (int32_t)(game_rand() % (ROTS << 8));
	// From a sixth of a turn in 1 second to one in 4
	f->spin = (int16_t)(26 + game_rand() % 78);
	if (game_rand() & 1) f->spin = -f->spin;
	if (near) {
		// Bigger ones are nearer, so fall faster and drift further
		f->vy = GAME_PX(1) * (40 + r * 2 + (int32_t)(game_rand() % 16)) / 100;
		f->sway = 6 + r / 2 + game_rand() % 8;
		f->land = 380 + game_rand() % 110;
	}
	else {
		f->vy = GAME_PX(1) * (25 + (int32_t)(game_rand() % 25)) / 100;
		f->sway = 3 + game_rand() % 6;
		f->land = 345 + game_rand() % 130;
	}
}

void xm_snow_init(void) {
	for (uint32_t d = 0; d < DESIGNS; ++d) {
		for (uint32_t r = 0; r < ROTS; ++r) {
			make_flake(&_flake[d][r], &_designs[d], r * (float)M_PI / 3.0f / ROTS);
		}
	}
	static const char* const dot1[] = { "w" };
	static const char* const dot2[] = { "ww", "ww" };
	static const char* const dot3[] = { ".w.", "www", ".w." };
	static const hstx_dvi_pixel_t pale[1] = { 0xdb };
	xm_art_make(&_dot[0], dot1, 1, "w", pale, 1, false);
	xm_art_make(&_dot[1], dot2, 2, "w", pale, 1, false);
	xm_art_make(&_dot[2], dot3, 3, "w", pale, 1, false);
	for (uint32_t i = 0; i < NEAR_MAX; ++i) {
		_near[i].design = i % DESIGNS;
		respawn(&_near[i], true, true);
	}
	for (uint32_t i = 0; i < FAR_MAX; ++i) {
		_far[i].design = i % 3;
		respawn(&_far[i], false, true);
	}
}

static void move(Flake_t* f, bool near) {
	f->y += f->vy;
	f->x += near ? _wind : _wind / 2;
	if (f->x < GAME_PX(-50)) f->x += GAME_PX(GAME_SCREEN_W + 100);
	if (f->x > GAME_PX(GAME_SCREEN_W + 50)) f->x -= GAME_PX(GAME_SCREEN_W + 100);
	f->turn = (f->turn + f->spin + (ROTS << 8)) % (ROTS << 8);
	if ((f->y >> GAME_FP) > f->land) respawn(f, near, false);
}

void xm_snow_move(uint32_t frame) {
	_frame = frame;
	// A breeze that gets up and dies away
	_wind = (game_sin(frame / 7) * 40 + game_sin(frame / 3 + 50) * 15) / 127;
	for (uint32_t i = 0; i < NEAR_MAX; ++i) move(&_near[i], true);
	for (uint32_t i = 0; i < FAR_MAX; ++i) move(&_far[i], false);
}

static int32_t sway(const Flake_t* f) {
	return game_sin(f->phase + (_frame >> 1)) * f->sway / 127;
}

void xm_snow_draw_near(void) {
	for (uint32_t i = 0; i < _near_n[_level]; ++i) {
		const Flake_t* f = &_near[i];
		const XmArt_t* a = &_flake[f->design][f->turn >> 8];
		const int32_t x = (f->x >> GAME_FP) + sway(f) - xm_art_w(a) / 2;
		const int32_t y = (f->y >> GAME_FP) - xm_art_h(a) / 2;
		xm_art_draw(a, x, y);
	}
}

void xm_snow_draw_far(void) {
	for (uint32_t i = 0; i < _far_n[_level]; ++i) {
		const Flake_t* f = &_far[i];
		xm_art_draw(&_dot[f->design], (f->x >> GAME_FP) + sway(f), f->y >> GAME_FP);
	}
}

void xm_snow_set_level(uint32_t level) {
	_level = level < XM_SNOW_LEVELS ? level : XM_SNOW_LEVELS - 1;
}

uint32_t xm_snow_level(void) {
	return _level;
}
