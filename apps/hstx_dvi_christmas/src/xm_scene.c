// Copyright (c) 2024 fruit-bat.

// See xm_scene.h. Each row is painted, a pixel at a time, into a line of
// colours, back to front, and then kept as runs of one colour. A colour
// below 256 is the screen's own; from 256 up it is one of the changing
// colours, looked up as the row is drawn.

#include "xm_scene.h"
#include "game_render.h"
#include "game_util.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

#define W GAME_SCREEN_W
#define H GAME_SCREEN_H

// The screen's 3 bits of red and green and 2 of blue, from 8 bits of each
#define CH(v, n) ((uint32_t)(((v) < 0 ? 0 : (v) > 255 ? 255 : (v)) * (n) + 127) / 255)
#define RGB(r, g, b) (uint16_t)((CH(r, 7) << 5) | (CH(g, 7) << 2) | CH(b, 3))

// The changing colours
enum {
	A_STAR_A = 0,  // the star's facets
	A_STAR_B,
	A_TWINKLE,     // four groups of twinkling stars
	A_GLINT = A_TWINKLE + 4, // four groups of sparkles on the snow
	A_TINSEL = A_GLINT + 4,  // two, alternating along the tinsel
	A_WINDOW = A_TINSEL + 2, // lit windows
	A_LIGHT,       // the tree's lights, LIGHT_HUES hues in LIGHT_PHASES groups
	A_COUNT = A_LIGHT + 6 * 3
};
#define LIGHT_HUES 6
#define LIGHT_PHASES 3
#define ANIM(a) (uint16_t)(256 + (a))

static hstx_dvi_pixel_t _anim[A_COUNT];

typedef struct {
	uint16_t x1; // the run ends before here, and the next starts
	uint16_t c;
} Run_t;

#define RUNS_MAX 20000
static Run_t _runs[RUNS_MAX];
static uint16_t _row[H + 1];
static uint32_t _runs_n = 0;
static uint32_t _runs_max = 0;

// ----------------------------------------------------------------------------
// Where things are

// The sky gets lighter down to the hills
#define SKY_LOW_Y 340

#define MOON_X 96
#define MOON_Y 92
#define MOON_R 24
#define MOON_GLOW 18

#define STAR_X XM_TREE_X
#define STAR_Y 52
#define STAR_OUT 26
#define STAR_IN 11
#define STAR_GLOW 44

static int16_t _far[W];  // the top of the far hills
static int16_t _near[W]; // the top of the snowy hills in front of them

// The tree, in tiers, each overlapping the one below
typedef struct {
	int16_t top, bot, hw; // half its width at the bottom
	int16_t droop;        // how far the branch tips hang below bot
	int16_t n;            // branch tips along the bottom
} Tier_t;

static const Tier_t _tiers[] = {
	{  70, 136,  52, 6,  4 },
	{ 104, 194,  84, 7,  6 },
	{ 150, 254, 112, 8,  7 },
	{ 202, 316, 138, 8,  8 },
	{ 258, 380, 164, 9, 10 },
};
#define TIERS (sizeof(_tiers) / sizeof(_tiers[0]))

#define TRUNK_X0 306
#define TRUNK_X1 334
#define TRUNK_Y0 360
#define TRUNK_Y1 410

// Lit from the moon, up on the left
#define G_LIGHT RGB(60, 150, 70)
#define G_MID RGB(25, 115, 40)
#define G_DARK RGB(10, 75, 25)
#define G_SHADOW RGB(0, 45, 15)
#define SNOW_LIT RGB(245, 250, 255)
#define SNOW_SHADE RGB(180, 195, 235)

typedef struct {
	int16_t x, y;
	uint8_t kind; // 0 dim, 1 twinkling, 2 bright with points
	uint8_t group;
} Star_t;
#define STARS 90
static Star_t _stars[STARS];

typedef struct {
	int16_t x, y, r;
	uint16_t c, dark, shine;
} Bauble_t;
#define BAUBLES_MAX 32
static Bauble_t _baubles[BAUBLES_MAX];
static uint32_t _baubles_n = 0;

typedef struct {
	int16_t x, y;
	uint8_t hue, phase;
} Light_t;
#define LIGHTS_MAX 96
static Light_t _lights[LIGHTS_MAX];
static uint32_t _lights_n = 0;

typedef struct {
	int16_t x, y;
	uint8_t group;
} Glint_t;
#define GLINTS 60
static Glint_t _glints[GLINTS];

// A string round a tier, sagging between its ends
typedef struct {
	float x0, y0, x1, y1, sag;
	bool tinsel; // else beads
} Garland_t;
static Garland_t _garlands[TIERS];

typedef struct {
	int16_t x, h;
} Pine_t;
static const Pine_t _pines[] = {
	{ 22, 26 }, { 44, 34 }, { 66, 22 }, { 112, 30 }, { 206, 22 },
	{ 470, 24 }, { 492, 32 }, { 606, 30 }, { 628, 22 },
};
#define PINES (sizeof(_pines) / sizeof(_pines[0]))

typedef struct {
	int16_t x0, y0, x1, y1;
	uint16_t box, dark, ribbon;
} Present_t;
static const Present_t _presents[] = {
	{ 214, 382, 256, 413, RGB(210, 30, 40), RGB(140, 15, 25), RGB(250, 210, 60) },
	{ 252, 394, 284, 416, RGB(30, 150, 70), RGB(15, 95, 40), RGB(220, 30, 40) },
	{ 356, 386, 394, 415, RGB(50, 90, 220), RGB(25, 50, 150), RGB(225, 230, 240) },
	{ 388, 398, 418, 416, RGB(230, 185, 40), RGB(160, 120, 20), RGB(200, 30, 40) },
};
#define PRESENTS (sizeof(_presents) / sizeof(_presents[0]))

#define CHURCH_X 548
#define COTTAGE_X 160

// ----------------------------------------------------------------------------
// Painting a row

// How far the tree and its star reach on each row, for things behind it
int16_t xm_tree_l[H], xm_tree_r[H];

static void tree_at(int32_t x, int32_t y) {
	if (x < xm_tree_l[y]) xm_tree_l[y] = (int16_t)x;
	if (x > xm_tree_r[y]) xm_tree_r[y] = (int16_t)x;
}

static uint16_t _buf[W];
// Where the tree's branches are on the row, for the decorations
static uint8_t _leaf[W];

// Blue, with only 4 shades, is dithered, a row at a time, so the runs stay
// long. Red and green, with 8, go in bands: dithered too they leave tinted
// lines.
static const float _bayer[4] = { 0.125f, 0.625f, 0.375f, 0.875f };

static uint16_t quant(float r, float g, float b, int32_t y) {
	const float d = _bayer[y & 3];
	int32_t ri = (int32_t)(r * 7.0f / 255.0f + 0.5f);
	int32_t gi = (int32_t)(g * 7.0f / 255.0f + 0.5f);
	int32_t bi = (int32_t)(b * 3.0f / 255.0f + d);
	ri = game_clamp(ri, 0, 7);
	gi = game_clamp(gi, 0, 7);
	bi = game_clamp(bi, 0, 3);
	return (uint16_t)((ri << 5) | (gi << 2) | bi);
}

static float sq(float v) { return v * v; }

// The sky's shades, from the top down: only blues that go together, as the
// screen's few dark colours otherwise turn green or grey
static const uint8_t _sky[] = { 0x01, 0x02, 0x26, 0x27, 0x4b, 0x6f, 0x93 };
#define SKY_SHADES (sizeof(_sky) / sizeof(_sky[0]))
// How far down the shades the sky gets by the hills
#define SKY_LOW 3.4f

// A shade from 0 up, dithered a row at a time between the two either side
static uint16_t sky_shade(float s, int32_t y) {
	int32_t i = (int32_t)s;
	if (s - i > _bayer[y & 3]) ++i;
	return _sky[game_clamp(i, 0, SKY_SHADES - 1)];
}

static void sky_row(int32_t y) {
	const float t = y < SKY_LOW_Y ? (float)y / SKY_LOW_Y : 1.0f;
	const float s = SKY_LOW * t * t * 0.6f + SKY_LOW * t * 0.4f;
	const uint16_t plain = sky_shade(s, y);
	for (int32_t x = 0; x < W; ++x) _buf[x] = plain;
	// A glow round the moon and the star
	const int32_t glows[2][4] = {
		{ MOON_X, MOON_Y, MOON_R + MOON_GLOW, 3 },
		{ STAR_X, STAR_Y, STAR_GLOW, 2 },
	};
	for (uint32_t i = 0; i < 2; ++i) {
		const int32_t gx = glows[i][0], gy = glows[i][1], gr = glows[i][2];
		if (y < gy - gr || y > gy + gr) continue;
		for (int32_t x = gx - gr; x <= gx + gr; ++x) {
			if (x < 0 || x >= W) continue;
			const float d = sqrtf(sq(x - gx) + sq(y - gy)) / gr;
			if (d >= 1.0f) continue;
			_buf[x] = sky_shade(s + sq(1.0f - d) * glows[i][3], y);
		}
	}
	// The moon, with a few darker seas
	if (y >= MOON_Y - MOON_R && y <= MOON_Y + MOON_R) {
		static const int8_t seas[][3] = { { -8, -6, 6 }, { 6, 4, 8 }, { -4, 10, 4 }, { 10, -10, 3 } };
		for (int32_t x = MOON_X - MOON_R; x <= MOON_X + MOON_R; ++x) {
			if (sq(x - MOON_X) + sq(y - MOON_Y) > sq(MOON_R)) continue;
			uint16_t c = RGB(250, 245, 205);
			for (uint32_t i = 0; i < 4; ++i) {
				if (sq(x - MOON_X - seas[i][0]) + sq(y - MOON_Y - seas[i][1]) <= sq(seas[i][2])) c = RGB(215, 210, 180);
			}
			_buf[x] = c;
		}
	}
	for (uint32_t i = 0; i < STARS; ++i) {
		const Star_t* s = &_stars[i];
		const int32_t dy = y - s->y;
		if (dy < -1 || dy > 1) continue;
		const uint16_t bright = s->kind ? ANIM(A_TWINKLE + s->group) : RGB(150, 150, 190);
		if (dy == 0) {
			_buf[s->x] = bright;
			if (s->kind == 2) {
				if (s->x > 0) _buf[s->x - 1] = RGB(140, 140, 190);
				if (s->x < W - 1) _buf[s->x + 1] = RGB(140, 140, 190);
			}
		}
		else if (s->kind == 2) {
			_buf[s->x] = RGB(140, 140, 190);
		}
	}
}

// The snow, lit by the moon, brighter towards the front
static uint16_t snow(int32_t x, int32_t y, float shade) {
	const float t = (float)(y - 320) / (H - 320);
	float r = 150 + 95 * t, g = 162 + 88 * t, b = 205 + 50 * t;
	// The tree's shadow, away from the moon
	const float sh = sq((x - 440) / 130.0f) + sq((y - 404) / 11.0f);
	if (sh < 1.0f) shade *= 0.8f;
	return quant(r * shade, g * shade, b * shade, y);
}

static void hills_row(int32_t y) {
	for (int32_t x = 0; x < W; ++x) {
		if (y >= _near[x]) {
			// Just below the top of the hill is in shadow, as the hill turns away
			_buf[x] = snow(x, y, y < _near[x] + 3 ? 0.92f : 1.0f);
		}
		else if (y >= _far[x]) {
			_buf[x] = quant(95, 105, 160, y);
		}
	}
	for (uint32_t i = 0; i < GLINTS; ++i) {
		if (_glints[i].y == y) _buf[_glints[i].x] = ANIM(A_GLINT + _glints[i].group);
	}
}

// A little pine on the hills: three tiers, snow on the left of each
static void pines_row(int32_t y) {
	for (uint32_t i = 0; i < PINES; ++i) {
		const Pine_t* p = &_pines[i];
		const int32_t base = _near[p->x] + 3;
		const int32_t top = base - p->h;
		if (y < top || y >= base) continue;
		if (y >= base - 3) {
			// The trunk
			for (int32_t x = p->x - 1; x <= p->x + 1; ++x) _buf[x] = RGB(50, 35, 30);
			continue;
		}
		// In thirds, each wider at its bottom
		const int32_t third = (p->h - 3) / 3;
		const int32_t k = (y - top) % third;
		const int32_t tier = (y - top) / third;
		const int32_t hw = 2 + (k * (4 + tier * 3)) / third;
		for (int32_t x = p->x - hw; x <= p->x + hw; ++x) {
			if (x < 0 || x >= W) continue;
			_buf[x] = k >= third - 2 && x < p->x ? RGB(210, 220, 245) : RGB(20, 50, 55);
		}
	}
}

// A building of walls and a snowy roof, its windows lit
static void rect(int32_t y, int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) {
	if (y < y0 || y >= y1) return;
	for (int32_t x = x0; x < x1; ++x) if (x >= 0 && x < W) _buf[x] = c;
}

static void church_row(int32_t y) {
	const int32_t base = _near[CHURCH_X] + 6;
	const uint16_t wall = RGB(70, 70, 105), wall_dark = RGB(50, 50, 80);
	const uint16_t roof = RGB(220, 230, 250);
	// The nave, its roof sloping up from the eaves to the ridge
	if (y >= base - 38 && y < base - 24) {
		const int32_t k = y - (base - 38);
		rect(y, CHURCH_X - 16 - k / 2, y, CHURCH_X + 34 + k / 2, y + 1, roof);
	}
	rect(y, CHURCH_X - 16, base - 24, CHURCH_X + 34, base, wall);
	rect(y, CHURCH_X + 28, base - 24, CHURCH_X + 34, base, wall_dark);
	for (int32_t i = 0; i < 3; ++i) {
		const int32_t wx = CHURCH_X - 6 + i * 13;
		rect(y, wx + 1, base - 19, wx + 4, base - 18, ANIM(A_WINDOW));
		rect(y, wx, base - 18, wx + 5, base - 10, ANIM(A_WINDOW));
	}
	// The tower and its spire
	const int32_t tx = CHURCH_X - 30;
	rect(y, tx, base - 50, tx + 16, base, wall);
	rect(y, tx + 12, base - 50, tx + 16, base, wall_dark);
	rect(y, tx + 6, base - 42, tx + 10, base - 34, ANIM(A_WINDOW));
	rect(y, tx + 5, base - 12, tx + 11, base, RGB(60, 35, 20));
	if (y >= base - 80 && y < base - 50) {
		const int32_t hw = (y - (base - 80)) * 9 / 30;
		for (int32_t x = tx + 8 - hw; x <= tx + 8 + hw; ++x) _buf[x] = x <= tx + 8 ? roof : RGB(160, 170, 210);
	}
	if (y >= base - 86 && y < base - 80) {
		// A cross on top
		rect(y, tx + 8, y, tx + 9, y + 1, RGB(230, 200, 90));
		if (y == base - 84) rect(y, tx + 6, y, tx + 11, y + 1, RGB(230, 200, 90));
	}
}

static void cottage_row(int32_t y) {
	const int32_t base = _near[COTTAGE_X] + 5;
	const int32_t x0 = COTTAGE_X - 16, x1 = COTTAGE_X + 16;
	rect(y, x1 - 8, base - 34, x1 - 3, base - 20, RGB(90, 60, 50));
	if (y >= base - 32 && y < base - 18) {
		const int32_t k = y - (base - 32);
		const int32_t hw = 4 + k * 3 / 2;
		for (int32_t x = COTTAGE_X - hw; x <= COTTAGE_X + hw; ++x) _buf[x] = x < COTTAGE_X + hw / 2 ? RGB(225, 235, 250) : RGB(170, 180, 220);
	}
	rect(y, x0, base - 18, x1, base, RGB(110, 80, 70));
	rect(y, x0 + 5, base - 13, x0 + 11, base - 6, ANIM(A_WINDOW));
	rect(y, x1 - 11, base - 13, x1 - 5, base - 6, ANIM(A_WINDOW));
}

// ----------------------------------------------------------------------------
// The tree

static float tier_hw(const Tier_t* t, int32_t y) {
	const float f = (float)(y - t->top) / (t->bot - t->top);
	const float w = t->hw * (f < 1.0f ? f : 1.0f);
	// Branches poking out along the sides, a layer every 12 rows
	return w + 5.0f * f * ((y - t->top) % 12) / 12.0f;
}

// How far below bot the bottom edge hangs at x, from 0 to 1 of the droop
static float tier_tip(const Tier_t* t, int32_t x) {
	const float u = (float)(x - (XM_TREE_X - t->hw)) * t->n / (2.0f * t->hw);
	const float f = u - floorf(u);
	return 1.0f - sq(2.0f * f - 1.0f);
}

static float tier_edge(const Tier_t* t, int32_t x) {
	return t->bot + t->droop * tier_tip(t, x);
}

static bool in_tier(const Tier_t* t, int32_t x, int32_t y) {
	if (y < t->top) return false;
	const int32_t dx = x - XM_TREE_X;
	if (fabsf((float)dx) > tier_hw(t, y)) return false;
	if (dx < -t->hw || dx > t->hw) return false;
	return y <= tier_edge(t, x);
}

static bool in_tree(int32_t x, int32_t y) {
	for (uint32_t i = 0; i < TIERS; ++i) if (in_tier(&_tiers[i], x, y)) return true;
	return false;
}

static void tree_row(int32_t y) {
	memset(_leaf, 0, sizeof(_leaf));
	rect(y, TRUNK_X0, TRUNK_Y0, TRUNK_X1, TRUNK_Y1, RGB(95, 55, 25));
	rect(y, TRUNK_X1 - 9, TRUNK_Y0, TRUNK_X1, TRUNK_Y1, RGB(60, 35, 15));
	// From the bottom tier up, each over the one below
	for (int32_t i = TIERS - 1; i >= 0; --i) {
		const Tier_t* t = &_tiers[i];
		if (y < t->top || y > t->bot + t->droop) continue;
		const int32_t x0 = XM_TREE_X - t->hw - 6, x1 = XM_TREE_X + t->hw + 6;
		for (int32_t x = x0; x <= x1; ++x) {
			if (!in_tier(t, x, y)) continue;
			const float rel = (float)(x - XM_TREE_X) / tier_hw(t, y);
			int32_t shade = rel < -0.5f ? 0 : rel < 0.35f ? 1 : 2;
			// In the shade of the tier above
			if (i > 0) {
				const Tier_t* a = &_tiers[i - 1];
				if (x >= XM_TREE_X - a->hw && x <= XM_TREE_X + a->hw && y < tier_edge(a, x) + 10) ++shade;
			}
			static const uint16_t greens[4] = { G_LIGHT, G_MID, G_DARK, G_SHADOW };
			uint16_t c = greens[shade > 3 ? 3 : shade];
			// Snow lying along the hanging tips
			const float tip = tier_tip(t, x);
			const float e = tier_edge(t, x);
			if (tip > 0.3f && y > e - 6.0f && y <= e - 2.5f) c = rel < 0.35f ? SNOW_LIT : SNOW_SHADE;
			_buf[x] = c;
			_leaf[x] = 1;
			tree_at(x, y);
		}
	}
}

static void garland_row(int32_t y) {
	for (uint32_t i = 0; i < TIERS; ++i) {
		const Garland_t* g = &_garlands[i];
		const float lo = fminf(g->y0, g->y1) - 4, hi = fmaxf(g->y0, g->y1) + g->sag + 4;
		if (y < lo || y > hi) continue;
		for (int32_t x = (int32_t)g->x0; x <= (int32_t)g->x1; ++x) {
			if (!_leaf[x]) continue;
			const float u = (x - g->x0) / (g->x1 - g->x0);
			const float yc = g->y0 + (g->y1 - g->y0) * u + g->sag * 4.0f * u * (1.0f - u);
			const float slope = (g->y1 - g->y0) / (g->x1 - g->x0) + g->sag * 4.0f * (1.0f - 2.0f * u) / (g->x1 - g->x0);
			const float dy = fabsf(y - yc) / sqrtf(1.0f + slope * slope);
			if (g->tinsel) {
				if (dy <= 1.6f) _buf[x] = ANIM(A_TINSEL + ((x >> 2) & 1));
			}
			else {
				// Beads every 7 pixels along
				const float bx = roundf((x - g->x0) / 7.0f) * 7.0f + g->x0;
				const float bu = (bx - g->x0) / (g->x1 - g->x0);
				const float by = g->y0 + (g->y1 - g->y0) * bu + g->sag * 4.0f * bu * (1.0f - bu);
				const float d = sq(x - bx) + sq(y - by);
				if (d <= 3.0f) _buf[x] = d < 1.0f && x < bx + 0.5f ? RGB(255, 255, 255) : RGB(190, 195, 220);
			}
		}
	}
}

static void baubles_row(int32_t y) {
	for (uint32_t i = 0; i < _baubles_n; ++i) {
		const Bauble_t* b = &_baubles[i];
		if (y < b->y - b->r - 3 || y > b->y + b->r) continue;
		if (y < b->y - b->r) {
			// The cap, and its loop of thread
			rect(y, b->x - 1, b->y - b->r - 2, b->x + 2, b->y - b->r, RGB(200, 180, 90));
			rect(y, b->x, b->y - b->r - 3, b->x + 1, b->y - b->r - 2, RGB(200, 180, 90));
			continue;
		}
		for (int32_t x = b->x - b->r; x <= b->x + b->r; ++x) {
			const float d = sq(x - b->x) + sq(y - b->y);
			if (d > sq(b->r + 0.3f)) continue;
			const float lx = x - (b->x - b->r * 0.3f), ly = y - (b->y - b->r * 0.3f);
			uint16_t c = b->c;
			if (sq(lx) + sq(ly) <= sq(b->r * 0.28f)) c = b->shine;
			else if (sq(lx) + sq(ly) > sq(b->r * 1.08f)) c = b->dark;
			_buf[x] = c;
		}
	}
}

static void lights_row(int32_t y) {
	for (uint32_t i = 0; i < _lights_n; ++i) {
		const Light_t* l = &_lights[i];
		const int32_t dy = y - l->y;
		if (dy < -2 || dy > 2) continue;
		const int32_t hw = 2 - game_abs(dy);
		for (int32_t x = l->x - hw; x <= l->x + hw; ++x) _buf[x] = ANIM(A_LIGHT + l->hue * LIGHT_PHASES + l->phase);
	}
}

// Whether a point is in a five pointed star, and which of its ten facets
static int32_t star_facet(int32_t x, int32_t y) {
	const float dx = x - STAR_X, dy = y - STAR_Y;
	const float d = sqrtf(dx * dx + dy * dy);
	if (d > STAR_OUT) return -1;
	// The angle round from the top point, clockwise
	float a = atan2f(dx, -dy);
	if (a < 0) a += 2.0f * (float)M_PI;
	const float sector = (float)M_PI / 5.0f;
	const int32_t k = (int32_t)(a / sector);
	const float a0 = k * sector;
	// From a point to the notch, or a notch to a point
	const float r0 = (k & 1) ? STAR_IN : STAR_OUT, r1 = (k & 1) ? STAR_OUT : STAR_IN;
	const float px0 = r0 * sinf(a0), py0 = r0 * cosf(a0);
	const float px1 = r1 * sinf(a0 + sector), py1 = r1 * cosf(a0 + sector);
	const float qx = dx, qy = -dy;
	// Inside if on the same side of that edge as the middle
	const float cross = (px1 - px0) * (qy - py0) - (py1 - py0) * (qx - px0);
	const float mid = (px1 - px0) * (0 - py0) - (py1 - py0) * (0 - px0);
	if (cross * mid < 0) return -1;
	return k;
}

static void star_row(int32_t y) {
	if (y < STAR_Y - STAR_OUT || y > STAR_Y + STAR_OUT) return;
	for (int32_t x = STAR_X - STAR_OUT; x <= STAR_X + STAR_OUT; ++x) {
		const int32_t k = star_facet(x, y);
		if (k < 0) continue;
		// Each point lit on one side, as if cut from gold
		_buf[x] = ANIM((k & 1) ? A_STAR_B : A_STAR_A);
		tree_at(x, y);
	}
}

static void base_row(int32_t y) {
	// Snow heaped round the trunk
	if (y >= 402 && y <= 418) {
		for (int32_t x = XM_TREE_X - 66; x <= XM_TREE_X + 66; ++x) {
			const float d = sq((x - XM_TREE_X) / 66.0f) + sq((y - 412) / 9.0f);
			if (d <= 1.0f && y <= 412) _buf[x] = x < XM_TREE_X + 20 ? SNOW_LIT : RGB(215, 225, 250);
		}
	}
	for (uint32_t i = 0; i < PRESENTS; ++i) {
		const Present_t* p = &_presents[i];
		const int32_t cx = (p->x0 + p->x1) / 2, cy = (p->y0 + p->y1) / 2;
		// A bow of two loops on top
		if (y >= p->y0 - 6 && y < p->y0) {
			for (int32_t x = cx - 10; x <= cx + 10; ++x) {
				const float l = sq((x - (cx - 5)) / 5.0f) + sq((y - (p->y0 - 3)) / 3.2f);
				const float r = sq((x - (cx + 5)) / 5.0f) + sq((y - (p->y0 - 3)) / 3.2f);
				if ((l <= 1.0f && l >= 0.25f) || (r <= 1.0f && r >= 0.25f)) _buf[x] = p->ribbon;
			}
		}
		if (y < p->y0 || y >= p->y1) continue;
		for (int32_t x = p->x0; x < p->x1; ++x) {
			uint16_t c = x >= p->x1 - (p->x1 - p->x0) / 4 ? p->dark : p->box;
			if (game_abs(x - cx) <= 2 || game_abs(y - cy) <= 1) c = p->ribbon;
			_buf[x] = c;
		}
	}
}

// ----------------------------------------------------------------------------

static float frand(void) {
	return (game_rand() & 0xffff) / 65536.0f;
}

static void place(void) {
	for (int32_t x = 0; x < W; ++x) {
		_far[x] = (int16_t)(296 + 12 * sinf(x * 0.009f + 0.7f) + 6 * sinf(x * 0.023f + 2.1f));
		_near[x] = (int16_t)(340 + 9 * sinf(x * 0.012f + 0.3f) + 5 * sinf(x * 0.033f + 1.3f));
	}
	for (uint32_t i = 0; i < STARS; ++i) {
		Star_t* s = &_stars[i];
		do {
			s->x = 2 + game_rand() % (W - 4);
			s->y = 2 + game_rand() % 290;
		} while (sq(s->x - MOON_X) + sq(s->y - MOON_Y) < sq(MOON_R + 12) || s->y >= _far[s->x] - 4);
		const uint32_t k = game_rand() % 10;
		s->kind = k < 5 ? 0 : k < 9 ? 1 : 2;
		s->group = game_rand() & 3;
	}
	for (uint32_t i = 0; i < GLINTS; ++i) {
		Glint_t* g = &_glints[i];
		do {
			g->x = game_rand() % W;
			g->y = 352 + game_rand() % (H - 354);
		} while (g->y < _near[g->x] + 4 || (g->x > 180 && g->x < 460 && g->y < 420));
		g->group = game_rand() & 3;
	}
	// A string round each tier, sloping down to the right as if it wound round
	for (uint32_t i = 0; i < TIERS; ++i) {
		const Tier_t* t = &_tiers[i];
		Garland_t* g = &_garlands[i];
		const int32_t ya = t->top + (t->bot - t->top) * 50 / 100;
		const int32_t yb = t->top + (t->bot - t->top) * 82 / 100;
		g->x0 = XM_TREE_X - tier_hw(t, ya) * 0.95f;
		g->y0 = ya;
		g->x1 = XM_TREE_X + tier_hw(t, yb) * 0.95f;
		g->y1 = yb;
		g->sag = 8 + i * 2;
		g->tinsel = (i & 1) == 0;
	}
	// Baubles, a few to a tier, not too close together
	static const uint16_t colours[5][3] = {
		{ RGB(220, 30, 40), RGB(120, 10, 20), RGB(255, 200, 200) },
		{ RGB(50, 100, 235), RGB(20, 40, 140), RGB(210, 230, 255) },
		{ RGB(240, 195, 40), RGB(150, 110, 10), RGB(255, 250, 210) },
		{ RGB(175, 60, 210), RGB(90, 25, 120), RGB(240, 210, 255) },
		{ RGB(205, 210, 230), RGB(110, 115, 150), RGB(255, 255, 255) },
	};
	static const uint8_t per_tier[TIERS] = { 2, 3, 5, 6, 7 };
	for (uint32_t i = 0; i < TIERS; ++i) {
		const Tier_t* t = &_tiers[i];
		for (uint32_t n = 0, tries = 0; n < per_tier[i] && tries < 400; ++tries) {
			const int32_t r = 6 + game_rand() % 3;
			const int32_t y = t->top + (int32_t)((t->bot - t->top) * (0.4f + 0.55f * frand()));
			const float hw = tier_hw(t, y) - r - 6;
			if (hw < 4) continue;
			const int32_t x = XM_TREE_X + (int32_t)((frand() * 2 - 1) * hw);
			bool ok = in_tree(x, y + r + 2);
			for (uint32_t j = 0; ok && j < _baubles_n; ++j) {
				if (sq(_baubles[j].x - x) + sq(_baubles[j].y - y) < sq(26)) ok = false;
			}
			if (!ok || _baubles_n >= BAUBLES_MAX) continue;
			const uint32_t c = _baubles_n % 5;
			_baubles[_baubles_n++] = (Bauble_t){ x, y, r, colours[c][0], colours[c][1], colours[c][2] };
			++n;
		}
	}
	// Lights all over, clear of the baubles and each other
	for (uint32_t tries = 0; tries < 4000 && _lights_n < LIGHTS_MAX; ++tries) {
		const int32_t x = XM_TREE_X - 170 + game_rand() % 340;
		const int32_t y = 80 + game_rand() % 310;
		if (!in_tree(x, y) || !in_tree(x - 4, y) || !in_tree(x + 4, y) || !in_tree(x, y + 4)) continue;
		bool ok = true;
		for (uint32_t j = 0; ok && j < _baubles_n; ++j) {
			if (sq(_baubles[j].x - x) + sq(_baubles[j].y - y) < sq(_baubles[j].r + 6)) ok = false;
		}
		for (uint32_t j = 0; ok && j < _lights_n; ++j) {
			if (sq(_lights[j].x - x) + sq(_lights[j].y - y) < sq(15)) ok = false;
		}
		if (!ok) continue;
		_lights[_lights_n] = (Light_t){ x, y, (uint8_t)(_lights_n % LIGHT_HUES), (uint8_t)(game_rand() % LIGHT_PHASES) };
		++_lights_n;
	}
}

// Keeps the row as runs
static void keep_row(int32_t y) {
	_row[y] = (uint16_t)_runs_n;
	const uint32_t first = _runs_n;
	for (int32_t x = 0; x < W; ) {
		const uint16_t c = _buf[x];
		int32_t e = x + 1;
		while (e < W && _buf[e] == c) ++e;
		if (_runs_n < RUNS_MAX) {
			_runs[_runs_n++] = (Run_t){ (uint16_t)e, c };
		}
		else {
			// Out of room: the rest of the row in one colour
			_runs[_runs_n - 1].x1 = W;
			break;
		}
		x = e;
	}
	if (_runs_n - first > _runs_max) _runs_max = _runs_n - first;
	_row[y + 1] = (uint16_t)_runs_n;
}

void xm_scene_init(void) {
	game_rand_seed(1225);
	place();
	_runs_n = 0;
	for (int32_t y = 0; y < H; ++y) {
		xm_tree_l[y] = W;
		xm_tree_r[y] = -1;
		sky_row(y);
		hills_row(y);
		pines_row(y);
		church_row(y);
		cottage_row(y);
		tree_row(y);
		garland_row(y);
		baubles_row(y);
		lights_row(y);
		star_row(y);
		base_row(y);
		keep_row(y);
	}
	xm_scene_frame(0);
	printf("xm_scene: %u runs, at most %u in a row, %u baubles, %u lights\n",
		(unsigned)_runs_n, (unsigned)_runs_max, (unsigned)_baubles_n, (unsigned)_lights_n);
}

uint32_t xm_scene_runs(void) { return _runs_n; }
uint32_t xm_scene_runs_max(void) { return _runs_max; }

// ----------------------------------------------------------------------------
// Moving the colours on

void xm_scene_frame(uint32_t frame) {
	// The star glows brighter and dimmer
	const int32_t s = game_sin(frame * 2);
	_anim[A_STAR_A] = s > 40 ? RGB(255, 255, 200) : RGB(255, 225, 60);
	_anim[A_STAR_B] = s > 40 ? RGB(250, 215, 60) : RGB(215, 160, 20);
	// Stars in the sky twinkle in turn
	for (uint32_t g = 0; g < 4; ++g) {
		const uint32_t k = ((frame >> 3) + g * 5) % 12;
		_anim[A_TWINKLE + g] = k == 0 ? RGB(150, 150, 190) : k < 3 ? RGB(255, 255, 255) : RGB(215, 215, 240);
	}
	// A sparkle now and then on the snow, a pale gold flash as the snow is
	// near white
	for (uint32_t g = 0; g < 4; ++g) {
		const uint32_t k = ((frame >> 2) + g * 7) % 26;
		_anim[A_GLINT + g] = k < 2 ? RGB(255, 240, 150) : k < 4 ? RGB(180, 220, 255) : RGB(230, 235, 250);
	}
	const bool tick = (frame >> 3) & 1;
	_anim[A_TINSEL] = tick ? RGB(255, 230, 110) : RGB(200, 150, 30);
	_anim[A_TINSEL + 1] = tick ? RGB(200, 150, 30) : RGB(255, 230, 110);
	_anim[A_WINDOW] = (frame % 97) < 3 ? RGB(230, 170, 40) : RGB(255, 210, 90);
	// The lights: each group off for a while in turn, then all on, then a
	// ripple of all of them
	static const uint16_t on[LIGHT_HUES] = {
		RGB(255, 40, 40), RGB(40, 255, 60), RGB(80, 140, 255), RGB(255, 230, 40), RGB(255, 140, 20), RGB(255, 110, 220)
	};
	static const uint16_t off[LIGHT_HUES] = {
		RGB(110, 10, 10), RGB(10, 100, 20), RGB(20, 40, 120), RGB(120, 100, 10), RGB(120, 60, 0), RGB(110, 40, 100)
	};
	const uint32_t cycle = (frame / 30) % 16;
	for (uint32_t h = 0; h < LIGHT_HUES; ++h) {
		for (uint32_t p = 0; p < LIGHT_PHASES; ++p) {
			bool lit;
			if (cycle < 9) lit = (cycle % LIGHT_PHASES) != p;
			else if (cycle < 12) lit = true;
			else lit = ((frame >> 2) + p * 2 + h) % 6 < 4;
			_anim[A_LIGHT + h * LIGHT_PHASES + p] = lit ? on[h] : off[h];
		}
	}
}

// d1 and d2 are not used
static void __not_in_flash_func(scene_renderer)(
	const void* d1,
	const void* d2,
	hstx_dvi_row_t* r,
	const int32_t x,
	const int32_t row,
	const SpriteId spriteId
) {
	const Run_t* u = &_runs[_row[row]];
	const Run_t* const e = &_runs[_row[row + 1]];
	uint8_t* const b = r->b;
	uint32_t i = 0;
	for (; u < e; ++u) {
		const uint32_t c = u->c;
		const uint32_t p = c < 256 ? c : _anim[c - 256];
		const uint32_t i1 = u->x1;
		if (i1 - i >= 8) {
			while (i & 3) b[i++] = p;
			const uint32_t pq = p * 0x01010101u;
			for (; i + 4 <= i1; i += 4) r->w[i >> 2] = pq;
		}
		while (i < i1) b[i++] = p;
	}
}

void xm_scene_draw(void) {
	game_spr_add(0, 0, W, H, NULL, NULL, scene_renderer);
}
