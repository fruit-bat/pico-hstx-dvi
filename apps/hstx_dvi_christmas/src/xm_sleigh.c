// Copyright (c) 2024 fruit-bat.

// See xm_sleigh.h. The sleigh and the reindeer are drawn at the start from
// simple shapes, the reindeer at four points in a gallop. They fly on a
// path rising gently from left to right, with a slow swoop in it; each
// reindeer bobs as it gallops, and the reins run from the driver's hand to
// the team.

#include "xm_sleigh.h"
#include "xm_art.h"
#include "xm_canvas.h"
#include "xm_scene.h"
#include "game_render.h"
#include "game_util.h"
#include <math.h>
#ifdef GAME_HOST
#include <stdio.h>
#include <stdlib.h>
#endif

#define TEAM 4
#define GALLOP 4
#define GALLOP_FRAMES 5
// How many times bigger than they are worked out the sleigh and the
// reindeer are drawn. On the PC, XM_SLEIGH="sleigh,team" sets them, for
// trying sizes.
#ifndef XM_SLEIGH_K
#define XM_SLEIGH_K 1.0f
#endif
#ifndef XM_TEAM_K
#define XM_TEAM_K 1.8f
#endif
static float _sleigh_k = XM_SLEIGH_K;
static float _team_k = XM_TEAM_K;
// While drawing one or the other
static float _k;

// A reindeer's picture, and the room each takes in the team
#define DEER_W ((int32_t)(36 * _team_k) + 1)
#define DEER_H ((int32_t)(24 * _team_k) + 1)
#define DEER_GAP ((int32_t)(40 * _team_k))
#define SLEIGH_W ((int32_t)(60 * _sleigh_k) + 1)
#define SLEIGH_H ((int32_t)(42 * _sleigh_k) + 1)
// From the sleigh's left to the nearest reindeer's
#define TEAM_X ((int32_t)(57 * _sleigh_k) + (int32_t)(4 * _team_k))
// Where the reins go, in the pictures
#define HAND_X ((int32_t)(41 * _sleigh_k))
#define HAND_Y ((int32_t)(17 * _sleigh_k))
// The reins go to the top of the harness, at the shoulders
#define REINS_X ((int32_t)(21 * _team_k))
#define REINS_Y ((int32_t)(6 * _team_k))
// How far below his hand the reins meet the team. On the PC, a third number
// in XM_SLEIGH sets it.
#ifndef XM_TEAM_DROP
#define XM_TEAM_DROP 10
#endif
static int32_t _team_drop = XM_TEAM_DROP;
// The reindeer fly that far below his hand, rising less steeply than the
// path, so the team stays close to the sleigh
#define TEAM_Y (HAND_Y - REINS_Y + _team_drop)

// Pixels a frame, in GAME_FP fixed point
#define SPEED (GAME_PX(3) / 2)
#define START_X (-(TEAM_X + TEAM * DEER_GAP + 10))

static const char _deer_key[] = "bdecakry";
static const hstx_dvi_pixel_t _deer_colours[] = {
	0x88, // b brown
	0x64, // d dark brown
	0x44, // e the far legs
	0xfa, // c cream
	0xd5, // a antler
	0x00, // k eye and nose
	0xc0, // r red harness
	0xf8, // y gold bells
};

static const char _sleigh_key[] = "rRgGswpfkbBtv";
static const hstx_dvi_pixel_t _sleigh_colours[] = {
	0xc0, // r red
	0x80, // R dark red, in shadow
	0xf8, // g gold
	0xb0, // G dark gold
	0x8d, // s the sack
	0xff, // w white fur and beard
	0xf6, // p face
	0x1c, // f a green present
	0x00, // k black boots and belt
	0x2b, // b a blue present
	0x6d, // B the sack's shadow
	0xe0, // t a red present
	0xfc, // v the present's ribbon
};

static XmCanvas_t _cv;
static XmArt_t _team[GALLOP];
static XmArt_t _sleigh;
static XmArt_t _spark[3];

// The legs at each point in the gallop: knee and hoof, front then hind
static const float _gallop[GALLOP][2][4] = {
	// Stretched out, front and back
	{ { 27, 14, 32, 14 }, { 6, 14, 1, 15 } },
	// Front reaching down, hind coming through
	{ { 26, 16, 28, 19 }, { 7, 16, 5, 19 } },
	// Gathered up underneath
	{ { 25, 16, 22, 18 }, { 11, 16, 14, 18 } },
	// Opening out again
	{ { 27, 15, 30, 18 }, { 8, 16, 4, 18 } },
};

// The pictures are worked out at a small size and drawn _k times bigger, so
// the shapes stay as they were
static void limb(float ax, float ay, float bx, float by, float r0, float r1, char c) {
	xm_canvas_limb(&_cv, ax * _k, ay * _k, bx * _k, by * _k, r0 * _k, r1 * _k, c);
}

static void ellipse(float cx, float cy, float rx, float ry, char c) {
	xm_canvas_ellipse(&_cv, cx * _k, cy * _k, rx * _k, ry * _k, c);
}

static void mark(float cx, float cy, float rx, float ry, char c) {
	xm_canvas_mark_ellipse(&_cv, cx * _k, cy * _k, rx * _k, ry * _k, c);
}

// What was a pixel: an eye, a nose, a bell
static void dot(float x, float y, char c) {
	xm_canvas_ellipse(&_cv, (x + 0.5f) * _k, (y + 0.5f) * _k, 0.6f * _k, 0.6f * _k, c);
}

static void fly_leg(float hx, float hy, const float* k, float shift, char upper, char lower) {
	limb(hx + shift, hy, k[0] + shift, k[1], 1.5f, 0.9f, upper);
	limb(k[0] + shift, k[1], k[2] + shift, k[3], 0.8f, 0.7f, lower);
}

static void make_deer(XmArt_t* a, uint32_t g) {
	_k = _team_k;
	xm_canvas_clear(&_cv, DEER_W, DEER_H);
	// The far legs, behind and a little out of step
	const uint32_t f = (g + 1) % GALLOP;
	fly_leg(23, 11, _gallop[f][0], -2, 'e', 'e');
	fly_leg(9, 10, _gallop[f][1], 2, 'e', 'e');
	// Body, neck stretched forward, head up
	ellipse(9, 9.5f, 4.5f, 4, 'b');
	ellipse(15, 10, 8, 3.8f, 'b');
	ellipse(22, 9.5f, 4, 4.2f, 'b');
	mark(15, 13.5f, 8, 1.6f, 'd');
	ellipse(4.5f, 7.5f, 1.5f, 1.8f, 'c');
	limb(22, 8, 27.5f, 4, 3.0f, 2.0f, 'b');
	limb(27.5f, 4, 33, 5.5f, 2.2f, 1.4f, 'b');
	limb(25.5f, 3, 23, 2, 0.8f, 0.5f, 'd');
	dot(34, 5, 'k');
	dot(29, 3, 'k');
	// Little antlers swept back
	limb(27, 2.5f, 24, 0.5f, 0.6f, 0.5f, 'a');
	limb(26, 1.8f, 27.5f, 0, 0.5f, 0.5f, 'a');
	limb(28.5f, 2.5f, 26.5f, 0, 0.5f, 0.5f, 'a');
	// A harness with bells, round the chest and the middle
	limb(20.5f, 6, 23.5f, 13, 0.6f, 0.6f, 'r');
	limb(14, 6, 14, 13.5f, 0.6f, 0.6f, 'r');
	dot(23, 14, 'y');
	dot(14, 14, 'y');
	// The near legs
	fly_leg(23, 11, _gallop[g][0], 0, 'b', 'd');
	fly_leg(9, 10, _gallop[g][1], 0, 'b', 'd');
	xm_canvas_art(&_cv, a, _deer_key, _deer_colours, 1);
}

static void make_sleigh(void) {
	_k = _sleigh_k;
	xm_canvas_clear(&_cv, SLEIGH_W, SLEIGH_H);
	// The sack of presents at the back
	ellipse(13, 17, 7.5f, 8.5f, 's');
	mark(16, 20, 5, 6, 'B');
	ellipse(9, 7.5f, 3, 3, 't');
	limb(9, 4.5f, 9, 10.5f, 0.5f, 0.5f, 'v');
	ellipse(15, 8, 2.5f, 3.5f, 'f');
	ellipse(19.5f, 10, 2.5f, 2, 'b');
	// Father Christmas: coat, belt, fur, an arm out with the reins
	ellipse(33, 18, 6, 7.5f, 'r');
	limb(27.5f, 20, 38.5f, 20, 0.7f, 0.7f, 'k');
	limb(33, 11, 33, 24, 0.6f, 0.6f, 'w');
	limb(36, 14, 40, 17, 1.6f, 1.3f, 'r');
	ellipse(41, 17, 1.4f, 1.4f, 'k');
	// His head: face, beard, and a hat with a bobble flopping back
	ellipse(34.5f, 7, 2.8f, 2.8f, 'p');
	ellipse(35, 10.5f, 3.2f, 3, 'w');
	limb(32, 4, 36.5f, 4.5f, 1.4f, 1.4f, 'w');
	limb(34, 3.5f, 29, 1.5f, 2.2f, 0.8f, 'r');
	ellipse(28, 2, 1.4f, 1.4f, 'w');
	// The sleigh: a high curved back, low in the middle, curling up in front
	limb(6, 20, 6, 32, 4, 4, 'r');
	ellipse(24, 29, 19, 5.5f, 'r');
	limb(38, 29, 46, 23, 3.2f, 2.2f, 'r');
	limb(46, 23, 49, 19, 2.2f, 1.4f, 'r');
	mark(26, 33, 20, 2.5f, 'R');
	// Gold trim along the top and a scroll on the side
	limb(3, 17, 10, 17, 0.7f, 0.7f, 'g');
	limb(10, 24, 40, 24.5f, 0.6f, 0.6f, 'g');
	limb(40, 24.5f, 48, 18.5f, 0.6f, 0.6f, 'g');
	ellipse(22, 29.5f, 4, 2.2f, 'g');
	mark(22, 29.5f, 2.6f, 1.0f, 'r');
	// Runners, on two struts, curling up at the front
	limb(12, 34, 12, 38, 0.7f, 0.7f, 'G');
	limb(36, 34, 36, 38, 0.7f, 0.7f, 'G');
	limb(3, 39, 48, 39, 0.8f, 0.8f, 'g');
	limb(48, 39, 54, 35, 0.8f, 0.8f, 'g');
	limb(54, 35, 55, 31, 0.8f, 0.7f, 'g');
	limb(55, 31, 53, 30, 0.7f, 0.7f, 'g');
	xm_canvas_art(&_cv, &_sleigh, _sleigh_key, _sleigh_colours, 1);
}

// The trail: sparkles that fall a little and fade
#define SPARKS 40
#define SPARK_LIFE 60
typedef struct {
	int32_t x, y; // GAME_FP fixed point
	uint16_t age; // 0 if not in use
} Spark_t;
static Spark_t _sparks[SPARKS];

static int32_t _x;        // the sleigh's left, GAME_FP fixed point
static bool _flying = false;
static uint32_t _wait;    // frames until it next goes
static uint32_t _frame;
static XmLine_t _reins;

void xm_sleigh_init(void) {
#ifdef GAME_HOST
	const char* e = getenv("XM_SLEIGH");
	if (e) sscanf(e, "%f,%f,%d", &_sleigh_k, &_team_k, (int*)&_team_drop);
#endif
	for (uint32_t g = 0; g < GALLOP; ++g) make_deer(&_team[g], g);
	make_sleigh();
	static const char* const plus[] = { ".w.", "www", ".w." };
	static const char* const dot[] = { "w" };
	static const hstx_dvi_pixel_t gold[1] = { 0xfc }, white[1] = { 0xff }, dim[1] = { 0x90 };
	xm_art_make(&_spark[0], plus, 3, "w", gold, 1, false);
	xm_art_make(&_spark[1], dot, 1, "w", white, 1, false);
	xm_art_make(&_spark[2], dot, 1, "w", dim, 1, false);
	_wait = 900;
}

// The height of the path at x on the screen: rising to the right, swooping
static int32_t path_y(int32_t x) {
	return 175 - x * 70 / GAME_SCREEN_W + game_sin((uint32_t)(x + 400) * 256 / 900) * 22 / 127;
}

void xm_sleigh_go(void) {
	_x = GAME_PX(START_X);
	_flying = true;
}

bool xm_sleigh_flying(void) {
	return _flying;
}

void xm_sleigh_move(uint32_t frame) {
	_frame = frame;
	for (uint32_t i = 0; i < SPARKS; ++i) {
		Spark_t* s = &_sparks[i];
		if (!s->age) continue;
		s->y += GAME_PX(1) / 6;
		if (++s->age > SPARK_LIFE) s->age = 0;
	}
	if (!_flying) {
		if (_wait && --_wait == 0) xm_sleigh_go();
		return;
	}
	_x += SPEED;
	const int32_t x = _x >> GAME_FP;
	if (x > GAME_SCREEN_W + 10) {
		_flying = false;
		_wait = 1800 + game_rand() % 1800;
		return;
	}
	// A sparkle from under the runners every other frame
	if (frame & 1) {
		for (uint32_t i = 0; i < SPARKS; ++i) {
			Spark_t* s = &_sparks[i];
			if (s->age) continue;
			s->x = GAME_PX(x + 2 + (int32_t)(game_rand() % (uint32_t)(SLEIGH_W * 2 / 3)));
			s->y = GAME_PX(path_y(x) + SLEIGH_H - 6 + (int32_t)(game_rand() % 6));
			s->age = 1;
			break;
		}
	}
}

void xm_sleigh_draw(void) {
	for (uint32_t i = 0; i < SPARKS; ++i) {
		const Spark_t* s = &_sparks[i];
		if (!s->age) continue;
		// Bright and twinkling, then white, then fading
		const uint32_t k = s->age < 20 ? ((s->age >> 2) & 1) : s->age < 42 ? 1 : 2;
		xm_art_draw_behind(&_spark[k], (s->x >> GAME_FP) - (k ? 0 : 1), (s->y >> GAME_FP) - (k ? 0 : 1));
	}
	if (!_flying) return;
	const int32_t x = _x >> GAME_FP;
	const int32_t y = path_y(x);
	const uint32_t step = _frame / GALLOP_FRAMES;
	// The team, from the leader back, each a little out of step
	int32_t cx = 0, cy = 0;
	for (int32_t i = TEAM - 1; i >= 0; --i) {
		const int32_t dx = x + TEAM_X + i * DEER_GAP;
		const uint32_t g = (step + (uint32_t)i * 3) % GALLOP;
		const int32_t dy = y + (path_y(dx + DEER_W / 2) - y) * 2 / 5 + TEAM_Y - (g == 1 ? 1 : g == 3 ? -1 : 0);
		xm_art_draw_behind(&_team[g], dx, dy);
		if (i == 0) {
			cx = dx + REINS_X;
			cy = dy + REINS_Y;
		}
	}
	xm_art_draw_behind(&_sleigh, x, y);
	// The reins, from his hand to the team
	_reins = (XmLine_t){ x + HAND_X, y + HAND_Y, cx, cy, 0xb0 };
	xm_line_draw(&_reins);
}
