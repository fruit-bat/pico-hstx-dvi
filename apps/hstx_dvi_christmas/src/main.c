// Copyright (c) 2024 fruit-bat.

// A Christmas scene: a big decorated tree standing in the snow on a
// moonlit night, big snowflakes falling, reindeer walking by and now and
// then Father Christmas's sleigh flying over, while
// carols play on a MIDI synth, one after another.
//
// Left and right, or A, change the carol; up and down make it snow more or
// less; B shows the carol's name again; start turns the music off and on.

// This example requires an external digital video connector connected to
// GPIOs 12 through 19 (the HSTX-capable GPIOs) with appropriate
// current-limiting resistors, e.g. 270 ohms. The pinout used in this example
// matches the Pico DVI Sock board, which can be soldered onto a Pico 2:
// https://github.com/Wren6991/Pico-DVI-Sock

#include "hstx_dvi_core.h"
#include "hstx_dvi_sprite.h"
#include "app_led.h"
#include "pico/stdio.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include "game_render.h"
#include "game_pallet.h"
#include "game_util.h"
#include "xm_input.h"
#include "xm_sound.h"
#include "xm_scene.h"
#include "xm_snow.h"
#include "xm_deer.h"
#include "xm_sleigh.h"
#include "xm_art.h"

// How long the carol's name shows, and the quiet between carols
#define NAME_FRAMES 600
#define GAP_FRAMES 150

static GameText_t _name;
static uint32_t _carol = 0;
static uint32_t _name_left = 0;
static uint32_t _gap = 0;

static void play(uint32_t c) {
	_carol = c % XM_CAROLS;
	game_text_set(&_name, xm_carol_name(_carol), GAME_TEXT_BIG);
	_name_left = NAME_FRAMES;
	_gap = 0;
	game_music_play(_carol);
}

// The carol for the PC to report on
uint32_t xm_carol(void) {
	return _carol;
}

#if defined(HSTX_DVI_SPRITE_TIMING)
// How hard the renderer works: the least rows it kept ahead of the display in
// each second, printed, below 0 being a dropped frame
#define XM_LINE_CYCLES ((MODE_H_FRONT_PORCH + MODE_H_SYNC_WIDTH + MODE_H_BACK_PORCH + MODE_H_ACTIVE_PIXELS) * 10)
static void timing(uint32_t frame) {
	static int32_t ahead = 0x7fffffff;
	static uint32_t line_max = 0;
	const HstxDviSpriteTiming_t t = hstx_dvi_sprite_timing;
	if (!t.frame) return;
	if (t.ahead_min < ahead) ahead = t.ahead_min;
	if (t.line_max > line_max) line_max = t.line_max;
	if (frame % 60) return;
	const int32_t tenths = ahead * 10 / XM_LINE_CYCLES;
	const int32_t a = tenths < 0 ? -tenths : tenths;
	printf("frame %lu carol %lu snow %lu ahead %s%d.%d rows, slowest row %lu%%\n", (unsigned long)frame,
		(unsigned long)_carol, (unsigned long)xm_snow_level(), tenths < 0 ? "-" : "", (int)(a / 10), (int)(a % 10),
		(unsigned long)(line_max * 100 / XM_LINE_CYCLES));
	ahead = 0x7fffffff;
	line_max = 0;
}
#else
static void timing(uint32_t frame) {
	(void)frame;
}
#endif

static void main_loop(void) {
	static hstx_dvi_pixel_t gold[1] = { 0xfc };
	static hstx_dvi_pixel_t shadow[1] = { 0x01 };
	play(0);
	for (uint32_t frame = 0; ; ++frame) {
		xm_wait_for_frame();
		timing(frame);
		const uint16_t pressed = game_input_pressed();
		if (pressed & (XM_INP_BIT_R | XM_INP_BIT_A)) play(_carol + 1);
		if (pressed & XM_INP_BIT_L) play(_carol + XM_CAROLS - 1);
		if (pressed & XM_INP_BIT_U) xm_snow_set_level(xm_snow_level() + 1);
		if ((pressed & XM_INP_BIT_D) && xm_snow_level() > 0) xm_snow_set_level(xm_snow_level() - 1);
		if (pressed & XM_INP_BIT_B) _name_left = NAME_FRAMES;
		if (pressed & XM_INP_BIT_START) {
			game_music_set_on(!game_music_on());
			if (game_music_on()) play(_carol);
		}
		// A short quiet after each carol, then the next
		if (game_music_on() && !game_seq_tune_playing() && ++_gap > GAP_FRAMES) play(_carol + 1);
		if (_name_left) --_name_left;

		xm_scene_frame(frame);
		xm_snow_move(frame);
		xm_deer_move(frame);
		xm_sleigh_move(frame);

		game_spr_begin();
		xm_scene_draw();
		xm_snow_draw_near();
		xm_deer_draw();
		xm_snow_draw_far();
		// Far off in the sky, behind the snow
		xm_sleigh_draw();
		// Text goes straight into the row, so last, over the flakes
		if (_name_left) {
			game_spr_text_centre(&_name, 9, shadow);
			game_spr_text_centre(&_name, 8, gold);
		}
		game_spr_end();
	}
}

int main(void) {
	stdio_init_all();
	app_led_on();

	static const uint16_t pad_map[XM_INP_PAD_COUNT] = XM_INP_PAD_MAP;
	game_input_init_pad(XM_INP_GPIO_START, XM_INP_GPIO_COUNT, pad_map, XM_INP_PAD_COUNT);
	game_pallet_init();
	xm_scene_init();
	xm_snow_init();
	xm_deer_init();
	xm_sleigh_init();
	xm_art_report();

	// Initialize the HSTX DVI sprite system
	hstx_dvi_sprite_init_all();
	// After the display has set the clocks, which the MIDI UART's baud rate comes from
	xm_sound_init();

	sleep_ms(2000); // Allow time for initialization

	printf("HSTX DVI Christmas\n");

	main_loop();
}
