// Copyright (c) 2024 fruit-bat.

// The galaxies are made from three 16 bit numbers, the seed, turned like a
// Fibonacci sequence to give each system in turn, and twisted to give the next
// galaxy: the way the original Elite made its galaxies, with our own seed and
// syllables, so the systems are our own.

#include "galaxy.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef struct {
	uint16_t w0, w1, w2;
} Seed_t;

// The seed of the first galaxy, picked so that in every galaxy all but a few
// systems can be reached from one another a jump at a time
static const Seed_t _first = { 0xBB3B, 0x1DB2, 0x6DEC };

// The pairs of letters the names are made of. A dot is left out.
static const char _pairs[] = "..ZOQAXUVIKETUYOMABUJEPONIGADUWESILOFARUKYXAORAXULENIZOKUMA.Y.O.";

static void tweak(Seed_t* s) {
	const uint16_t t = (uint16_t)(s->w0 + s->w1 + s->w2);
	s->w0 = s->w1;
	s->w1 = s->w2;
	s->w2 = t;
}

// Turns each byte left one bit, for the next galaxy
static uint16_t twist(uint16_t x) {
	const uint32_t h = x >> 8, l = x & 0xff;
	return (uint16_t)((((h << 1) | (h >> 7)) & 0xff) << 8 | (((l << 1) | (l >> 7)) & 0xff));
}

static void make_system(Seed_t* s, GalaxySystem_t* sys) {
	sys->seed[0] = s->w0;
	sys->seed[1] = s->w1;
	sys->seed[2] = s->w2;
	sys->x = (uint8_t)(s->w1 >> 8);
	sys->y = (uint8_t)(s->w0 >> 8);
	sys->government = (s->w1 >> 3) & 7;
	sys->economy = (s->w0 >> 8) & 7;
	if (sys->government <= 1) sys->economy |= 2;
	uint32_t tech = ((s->w1 >> 8) & 3) + (sys->economy ^ 7) + (sys->government >> 1);
	if (sys->government & 1) ++tech;
	sys->tech = (uint8_t)(tech + 1);
	sys->population = (uint8_t)(4 * tech + sys->economy + sys->government + 1);
	sys->radius = (uint16_t)(256 * (((s->w2 >> 8) & 15) + 11) + sys->x);

	// Four pairs of letters, or three for a short name
	const bool long_name = s->w0 & 64;
	uint32_t n = 0;
	for (uint32_t i = 0; i < 4; ++i) {
		const uint32_t p = 2 * ((s->w2 >> 8) & 31);
		tweak(s);
		if (i == 3 && !long_name) continue;
		for (uint32_t j = 0; j < 2; ++j) {
			if (_pairs[p + j] != '.') sys->name[n++] = _pairs[p + j];
		}
	}
	sys->name[n] = 0;
}

void galaxy_make(uint32_t g, GalaxySystem_t systems[GALAXY_SYSTEMS]) {
	Seed_t s = _first;
	for (uint32_t i = 0; i < g % GALAXIES; ++i) {
		s.w0 = twist(s.w0);
		s.w1 = twist(s.w1);
		s.w2 = twist(s.w2);
	}
	for (uint32_t i = 0; i < GALAXY_SYSTEMS; ++i) make_system(&s, &systems[i]);
}

uint32_t galaxy_distance(const GalaxySystem_t* a, const GalaxySystem_t* b) {
	// The chart is twice as tall as it is shown
	const float dx = (float)a->x - (float)b->x;
	const float dy = ((float)a->y - (float)b->y) * 0.5f;
	return (uint32_t)(4.0f * sqrtf(dx * dx + dy * dy));
}

const char* const galaxy_economy_names[8] = {
	"Rich Industrial", "Average Industrial", "Poor Industrial", "Mainly Industrial",
	"Mainly Agricultural", "Rich Agricultural", "Average Agricultural", "Poor Agricultural"
};

const char* const galaxy_government_names[8] = {
	"Anarchy", "Feudal", "Multi-Government", "Dictatorship",
	"Communist", "Confederacy", "Democracy", "Corporate State"
};

// ----------------------------------------------------------------------------
// Who lives there

static const char* const _sizes[3] = { "Tiny", "Hulking", "Wiry" };
static const char* const _colours[6] = { "Violet", "Amber", "Silver", "Teal", "Crimson", "Spotted" };
static const char* const _looks[6] = { "Feathered", "Many-Legged", "Shelled", "Slithering", "Whiskered", "Glowing" };
static const char* const _kinds[8] = { "Moles", "Newts", "Beetles", "Squids", "Owls", "Humanoids", "Canines", "Snails" };

// Adds a word to a string of n bytes, with a space before it if needed
static void add_word(char* out, size_t n, const char* w) {
	const size_t l = strlen(out);
	snprintf(out + l, n - l, "%s%s", l ? " " : "", w);
}

void galaxy_species(const GalaxySystem_t* sys, char* out, size_t n) {
	if (!n) return;
	out[0] = 0;
	if (!(sys->seed[2] & 0x80)) {
		snprintf(out, n, "Human Colonials");
		return;
	}
	const uint32_t s2 = sys->seed[2] >> 8;
	const uint32_t size = (s2 >> 2) & 7;
	if (size < 3) add_word(out, n, _sizes[size]);
	const uint32_t colour = s2 >> 5;
	if (colour < 6) add_word(out, n, _colours[colour]);
	const uint32_t look = ((sys->seed[0] >> 8) ^ (sys->seed[1] >> 8)) & 7;
	if (look < 6) add_word(out, n, _looks[look]);
	add_word(out, n, _kinds[((s2 & 3) + look) & 7]);
}

// ----------------------------------------------------------------------------
// What the system is known for, a sentence made from the system's seed. A byte
// from 0x81 is one of the five choices on that line of the table below, picked
// at random; 0xB0 is the name of the system, 0xB1 the name made into "-ian",
// and 0xB2 a made-up name.

static const char* const _choices[][5] = {
	/* 81 */ { "\x82 is \x83 for \x84.", "\x82 is \x83 for \x84 and \x84.", "\x82 is \x85 by \x86.",
	           "\x82 is \x83 for \x84, if you can bear \x86.", "\x82 is a\x87 \x88." },
	/* 82 */ { "\xB0", "\xB0", "Little \xB0", "The world of \xB0", "Old \xB0" },
	/* 83 */ { "known", "admired", "talked about", "remembered", "celebrated" },
	/* 84 */ { "its \x8A \x8B", "the \xB1 \x8C", "its \x8D", "\x8E", "its \x8F \x90" },
	/* 85 */ { "pestered", "overrun", "haunted", "bothered", "menaced" },
	/* 86 */ { "\x91 \x92", "packs of \x93 hounds", "\x91 dust storms", "a plague of \x94", "\x91 moonquakes" },
	/* 87 */ { "n ordinary", " sleepy", " grey", " forgettable", " soggy" },
	/* 88 */ { "rock", "world", "backwater", "planet", "lump" },
	/* 89 */ { "", "", "", "", "" }, // not used
	/* 8A */ { "glowing", "singing", "floating", "purple", "ancient" },
	/* 8B */ { "moss meadows", "crystal caves", "\x95 forests", "tar lakes", "sky whales" },
	/* 8C */ { "\x96 \x97", "\xB2", "\x96 \xB2", "tree \x97", "giant \x97" },
	/* 8D */ { "nap festivals", "string theory", "hissing contests", "knitting circles", "\x98 opera" },
	/* 8E */ { "\xB1 \x99", "\x9A \x99", "\xB2 \x99", "fried \x97", "\xB1 \x9A tea" },
	/* 8F */ { "strange", "fragrant", "noisy", "famous", "dreadful" },
	/* 90 */ { "poetry", "music", "pottery", "dancing", "comedy" },
	/* 91 */ { "endless", "sudden", "howling", "freezing", "terrible" },
	/* 92 */ { "hailstorms", "floods", "eclipses", "volcanoes", "fogs" },
	/* 93 */ { "feral", "wild", "yapping", "space", "stray" },
	/* 94 */ { "fleas", "\x97s", "\xB2 mites", "comets", "tax inspectors" },
	/* 95 */ { "fungus", "wire", "glass", "bone", "cloud" },
	/* 96 */ { "spotted", "burrowing", "talking", "winged", "fluffy" },
	/* 97 */ { "beetle", "newt", "yak", "squid", "mole" },
	/* 98 */ { "zero-G", "underwater", "\xB1", "silent", "very loud" },
	/* 99 */ { "pie", "jelly", "stew", "fritters", "cake" },
	/* 9A */ { "mouse", "fish", "cheese", "pepper", "vinegar" },
};
#define CHOICES (sizeof(_choices) / sizeof(_choices[0]))

// The pairs of letters the made-up names are made of
static const char _name_pairs[] = "ZOQAXUVIKETUYOMABUJEPONIGADUWESILOFARUKYXAORAXULENIZOKUMAYOSHEL";

typedef struct {
	uint32_t state;
	char* out;
	size_t n, len;
} Soup_t;

// A xorshift random number, 0 to 255
static uint32_t soup_random(Soup_t* r) {
	uint32_t x = r->state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	r->state = x;
	return x >> 24;
}

static void soup_char(Soup_t* r, char c) {
	if (r->len + 1 < r->n) {
		r->out[r->len++] = c;
		r->out[r->len] = 0;
	}
}

static char lower(char c) {
	return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
}

static void soup(Soup_t* r, const GalaxySystem_t* sys, const char* source) {
	for (; *source; ++source) {
		const uint8_t c = (uint8_t)*source;
		if (c < 0x80) {
			soup_char(r, (char)c);
		}
		else if (c >= 0x81 && c < 0x81 + CHOICES) {
			soup(r, sys, _choices[c - 0x81][soup_random(r) % 5]);
		}
		else if (c == 0xB0 || c == 0xB1) {
			const char* name = sys->name;
			soup_char(r, name[0]);
			for (uint32_t i = 1; name[i]; ++i) {
				// "-ian" takes the place of a last vowel
				if (c == 0xB1 && !name[i + 1] && strchr("AEIOUY", name[i])) continue;
				soup_char(r, lower(name[i]));
			}
			if (c == 0xB1) {
				soup_char(r, 'i');
				soup_char(r, 'a');
				soup_char(r, 'n');
			}
		}
		else if (c == 0xB2) {
			const uint32_t len = 1 + soup_random(r) % 3;
			for (uint32_t i = 0; i < len; ++i) {
				const uint32_t x = 2 * (soup_random(r) % 32);
				soup_char(r, i ? lower(_name_pairs[x]) : _name_pairs[x]);
				soup_char(r, lower(_name_pairs[x + 1]));
			}
		}
	}
}

void galaxy_description(const GalaxySystem_t* sys, char* out, size_t n) {
	if (!n) return;
	out[0] = 0;
	Soup_t r = { ((uint32_t)sys->seed[1] << 16 | sys->seed[2]) | 1, out, n, 0 };
	// Stir it a little, as close seeds start alike
	for (uint32_t i = 0; i < 4; ++i) soup_random(&r);
	soup(&r, sys, "\x81");
}
