// Copyright (c) 2024 fruit-bat.

// See xm_deer.h. Each reindeer is drawn at the start from simple shapes:
// a barrel of a body with a deep chest and a pale rump, a thick neck with
// a shaggy pale mane under it, a long muzzle, sweeping antlers with tines,
// and legs with knees in front and hocks behind. The legs are worked out
// for each of the 8 steps of the walk: a foot moves 8 of the picture's
// pixels back while it is down, in 4 steps, which at 2 times the size is 4
// pixels on the screen a step.

#include "xm_deer.h"
#include "xm_art.h"
#include "xm_canvas.h"
#include "xm_scene.h"
#include "game_render.h"
#include "game_util.h"
#include <math.h>

#define SCALE 2
#define STEPS 8
#define STRIDE 4.0f

#define DEER_W 58
#define DEER_H 50
#define FOOT_Y (DEER_H - 1)

static const char _key[] = "bdecaAkhry";
static const hstx_dvi_pixel_t _colours[] = {
	0x88, // b brown
	0x64, // d dark brown: the belly and the lower legs
	0x44, // e darker still: the far legs
	0xfa, // c cream: the mane, the rump and the tail
	0xd5, // a antler
	0x8d, // A the far antler, in shadow
	0x00, // k eye and nose
	0x20, // h hooves
	0xc0, // r red collar
	0xf8, // y gold bell
};

static XmCanvas_t _cv;

// Where a foot is at a point in the walk, from 0 to 1: down and going back
// for the first half, then lifted and swung forward
static void foot(float p, float* dx, float* lift) {
	p -= floorf(p);
	if (p < 0.5f) {
		*dx = STRIDE - 4.0f * STRIDE * p;
		*lift = 0;
	}
	else {
		*dx = -STRIDE + 4.0f * STRIDE * (p - 0.5f);
		*lift = 3.0f * sinf((p - 0.5f) * 2.0f * (float)M_PI);
	}
}

// A front leg bends forward at the knee as it lifts, a hind leg back at the
// hock. dx is how far forward the foot is, lift how far off the ground.
static void leg(float hx, float hy, bool front, float dx, float lift, bool far) {
	const float fx = hx + dx, fy = FOOT_Y - 0.5f - lift;
	const float jy = 41.5f - lift * 0.6f;
	const char upper = far ? 'e' : 'b', lower = far ? 'e' : 'd';
	if (front) {
		const float jx = hx + dx * 0.4f + lift * 0.7f;
		xm_canvas_limb(&_cv, hx, hy, jx, jy, 2.4f, 1.3f, upper);
		xm_canvas_limb(&_cv, jx, jy, fx, fy - 1.0f, 1.2f, 1.0f, lower);
	}
	else {
		const float jx = hx + dx * 0.4f - 3.0f - lift * 0.3f;
		xm_canvas_limb(&_cv, hx, hy, jx, jy, 3.4f, 1.3f, upper);
		xm_canvas_limb(&_cv, jx, jy, fx, fy - 1.0f, 1.2f, 1.0f, lower);
	}
	// The hoof, broad and dark
	xm_canvas_limb(&_cv, fx - 1.0f, fy, fx + 1.2f, fy, 0.9f, 0.9f, 'h');
}

static void walk_leg(float hx, float hy, bool front, float p, bool far) {
	float dx, lift;
	foot(p, &dx, &lift);
	leg(hx, hy, front, dx, lift, far);
}

// Where the head is: the top of the neck, and how far it is turned down from
// held up, in radians. The head, its ear, eye, nose and antlers are drawn
// about the top of the neck, as they are with the head up, then turned.
typedef struct {
	float x, y, turn;
} Head_t;

// With the head up
#define HEAD_X 43.5f
#define HEAD_Y 17.0f
#define NECK_X 35.0f
#define NECK_Y 27.0f

static Head_t _head;

// A point given as it is with the head up, where it is with the head as it is
static void at(float x, float y, float* ox, float* oy) {
	const float lx = x - HEAD_X, ly = y - HEAD_Y;
	const float c = cosf(_head.turn), s = sinf(_head.turn);
	*ox = _head.x + lx * c - ly * s;
	*oy = _head.y + lx * s + ly * c;
}

static void head_limb(float ax, float ay, float bx, float by, float r0, float r1, char c) {
	float px, py, qx, qy;
	at(ax, ay, &px, &py);
	at(bx, by, &qx, &qy);
	xm_canvas_limb(&_cv, px, py, qx, qy, r0, r1, c);
}

static void antler(float ox, char c) {
	// The beam sweeps back and up over the neck, then curls forward
	head_limb(ox + 44, 15, ox + 41, 10, 1.1f, 1.0f, c);
	head_limb(ox + 41, 10, ox + 37, 6, 1.0f, 0.9f, c);
	head_limb(ox + 37, 6, ox + 34, 3, 0.9f, 0.9f, c);
	head_limb(ox + 34, 3, ox + 34, 0.5f, 0.9f, 0.7f, c);
	// Tines up and forward off it, and a brow tine out over the face
	head_limb(ox + 44, 14, ox + 48.5f, 11.5f, 0.9f, 0.6f, c);
	head_limb(ox + 41, 10, ox + 45, 5.5f, 0.8f, 0.6f, c);
	head_limb(ox + 37.5f, 6.5f, ox + 40.5f, 1.5f, 0.8f, 0.6f, c);
	head_limb(ox + 34.5f, 3, ox + 37.5f, 0.5f, 0.8f, 0.6f, c);
}

// A picture of a reindeer: walking at t through the walk, or standing still
// if t is below 0, with its head as given
static void make_pose(XmArt_t* a, float t, Head_t head) {
	_head = head;
	xm_canvas_clear(&_cv, DEER_W, DEER_H);
	const bool walking = t >= 0;
	// The far side, behind: legs half a stride round from the near ones
	if (walking) {
		walk_leg(35, 34, true, t + 0.75f, true);
		walk_leg(15, 32, false, t + 0.5f, true);
	}
	else {
		leg(35, 34, true, -1.5f, 0, true);
		leg(15, 32, false, 1.5f, 0, true);
	}
	antler(4, 'A');
	// The body: rump, barrel and deep chest
	xm_canvas_ellipse(&_cv, 11, 28.5f, 8, 7, 'b');
	xm_canvas_ellipse(&_cv, 24, 29.5f, 15, 7.5f, 'b');
	xm_canvas_ellipse(&_cv, 36, 29.5f, 7.5f, 8.5f, 'b');
	// Darker underneath, and the pale rump and tail
	xm_canvas_mark_ellipse(&_cv, 24, 36.5f, 14, 2.5f, 'd');
	xm_canvas_mark_ellipse(&_cv, 5, 28, 3.5f, 4.5f, 'c');
	xm_canvas_ellipse(&_cv, 3.5f, 24, 2, 2.5f, 'c');
	// The neck, and the mane hanging along the underside of it
	const float nx = head.x - NECK_X, ny = head.y - NECK_Y;
	const float nl = sqrtf(nx * nx + ny * ny);
	const float ux = nx / nl, uy = ny / nl;
	// Square to the neck, on its underside
	const float vx = -uy, vy = ux;
	xm_canvas_limb(&_cv, NECK_X, NECK_Y, head.x, head.y, 6.5f, 4.2f, 'b');
	xm_canvas_limb(&_cv, NECK_X + vx * 6.0f + ux * 1.5f, NECK_Y + vy * 6.0f + uy * 1.5f,
		head.x + vx * 3.2f - ux * 0.5f, head.y + vy * 3.2f - uy * 0.5f, 3.0f, 2.2f, 'c');
	// The head: a long muzzle, an ear back, the eye and a broad dark nose
	head_limb(HEAD_X, HEAD_Y, 53, 21, 4.2f, 2.7f, 'b');
	head_limb(41.5f, 15, 37.5f, 13, 1.4f, 0.8f, 'd');
	float ex, ey;
	at(46.2f, 16.2f, &ex, &ey);
	xm_canvas_plot(&_cv, (int32_t)ex, (int32_t)ey, 'k');
	at(54.5f, 21, &ex, &ey);
	xm_canvas_ellipse(&_cv, ex, ey, 1.6f, 1.5f, 'k');
	antler(0, 'a');
	// A red collar round the neck, with a gold bell under it
	const float cx = NECK_X + nx * 0.4f, cy = NECK_Y + ny * 0.4f;
	for (int32_t i = -6; i <= 6; ++i) {
		const float x = cx + vx * i * 0.95f, y = cy + vy * i * 0.95f;
		for (int32_t w = 0; w < 2; ++w) {
			const int32_t px = (int32_t)(x + ux * w), py = (int32_t)(y + uy * w);
			if (xm_canvas_drawn(&_cv, px, py)) xm_canvas_plot(&_cv, px, py, 'r');
		}
	}
	xm_canvas_ellipse(&_cv, cx + vx * 6.0f, cy + vy * 6.0f + 1.0f, 1.5f, 1.6f, 'y');
	// The near side, in front
	if (walking) {
		walk_leg(12, 32, false, t, false);
		walk_leg(38, 34, true, t + 0.25f, false);
	}
	else {
		leg(12, 32, false, -1.0f, 0, false);
		leg(38, 34, true, 1.0f, 0, false);
	}

	xm_canvas_art(&_cv, a, _key, _colours, SCALE);
}

// The head up, halfway down, and down at the snow, nibbling in two places
static const Head_t _heads[] = {
	{ HEAD_X, HEAD_Y, 0.0f },
	{ 46.0f, 28.0f, 0.42f },
	{ 47.0f, 37.5f, 0.85f },
	{ 48.0f, 38.5f, 0.95f },
};
enum { HEAD_UP = 0, HEAD_HALF, HEAD_DOWN, HEAD_NIBBLE, HEADS };

static XmArt_t _walk[STEPS];
static XmArt_t _stand[HEADS];

#define HERD 3
// Each walks on its own, at its own pace, coming back a while after it has
// gone off the side, at a new pace. A step of the walk is shown for each
// 4 pixels walked, so the feet on the ground stay put however fast it goes.
// Now and then one stops, puts its head down to graze for a while, and
// walks on.
typedef struct {
	int32_t x;      // GAME_FP fixed point
	int32_t speed;  // a frame, GAME_FP fixed point
	uint32_t wait;  // frames before it comes on
	int32_t y;      // its feet, a little up or down the slope
	uint32_t step0;
	uint32_t graze; // frames left of stopping to graze, or 0 if walking
	uint32_t graze_len;
	uint32_t rested; // frames walked since it last grazed
} Deer_t;
static Deer_t _herd[HERD];

// The nearest, lowest down, first, so it is in front
static const uint8_t _order[HERD] = { 2, 0, 1 };
static const int8_t _lane[HERD] = { 0, -8, 6 };

// Stopping: standing a moment, the head going down, grazing, and back up
#define STOP_FRAMES 18
#define LOWER_FRAMES 14
#define NIBBLE_FRAMES 16

static void enter(Deer_t* d, uint32_t wait) {
	d->x = GAME_PX(-DEER_W * SCALE);
	// From an amble to a brisk walk: 0.4 to 1.0 pixels a frame
	d->speed = GAME_PX(1) * (40 + (int32_t)(game_rand() % 61)) / 100;
	d->wait = wait;
	d->step0 = game_rand() % STEPS;
	d->graze = 0;
	d->rested = 0;
}

void xm_deer_init(void) {
	for (uint32_t i = 0; i < STEPS; ++i) make_pose(&_walk[i], (float)i / STEPS, _heads[HEAD_UP]);
	for (uint32_t i = 0; i < HEADS; ++i) make_pose(&_stand[i], -1.0f, _heads[i]);
	for (uint32_t i = 0; i < HERD; ++i) {
		_herd[i].y = _lane[i];
		enter(&_herd[i], 60 + i * 200);
	}
}

void xm_deer_move(uint32_t frame) {
	(void)frame;
	for (uint32_t i = 0; i < HERD; ++i) {
		Deer_t* d = &_herd[i];
		if (d->wait) {
			--d->wait;
			continue;
		}
		if (d->graze) {
			--d->graze;
			continue;
		}
		d->x += d->speed;
		++d->rested;
		// Stopping to graze now and then, well on the screen, not too often
		const int32_t x = d->x >> GAME_FP;
		if (d->rested > 240 && x > 20 && x < GAME_SCREEN_W - DEER_W * SCALE - 20 && game_rand() % 400 == 0) {
			d->graze_len = 2 * (STOP_FRAMES + LOWER_FRAMES) + 150 + game_rand() % 270;
			d->graze = d->graze_len;
			d->rested = 0;
		}
		if (x > GAME_SCREEN_W) enter(d, 120 + game_rand() % 600);
	}
}

// What a grazing one looks like, from how long it has been stopped
static const XmArt_t* graze_art(const Deer_t* d) {
	const uint32_t t = d->graze_len - d->graze;
	const uint32_t left = d->graze;
	if (t < STOP_FRAMES || left <= STOP_FRAMES) return &_stand[HEAD_UP];
	if (t < STOP_FRAMES + LOWER_FRAMES || left <= STOP_FRAMES + LOWER_FRAMES) return &_stand[HEAD_HALF];
	// Nibbling, with a pause now and then
	const uint32_t n = (t - STOP_FRAMES - LOWER_FRAMES) / NIBBLE_FRAMES;
	return &_stand[(n % 5) < 3 && (n & 1) ? HEAD_NIBBLE : HEAD_DOWN];
}

// For the PC: where one is, and how fast it goes, in 100ths of a pixel a frame
int32_t xm_deer_x(uint32_t i) { return _herd[i].wait ? -9999 : _herd[i].x >> GAME_FP; }
int32_t xm_deer_speed(uint32_t i) { return _herd[i].speed * 100 >> GAME_FP; }
bool xm_deer_grazing(uint32_t i) { return _herd[i].graze != 0; }

void xm_deer_draw(void) {
	for (uint32_t k = 0; k < HERD; ++k) {
		const Deer_t* d = &_herd[_order[k]];
		if (d->wait) continue;
		const int32_t x = d->x >> GAME_FP;
		if (x < -DEER_W * SCALE || x >= GAME_SCREEN_W) continue;
		// The step from how far it has walked
		const uint32_t walked = (uint32_t)((d->x >> GAME_FP) + DEER_W * SCALE);
		const XmArt_t* a = d->graze ? graze_art(d) : &_walk[(walked / 4 + d->step0) % STEPS];
		xm_art_draw(a, x, XM_GROUND_Y + d->y - xm_art_h(a));
	}
}
