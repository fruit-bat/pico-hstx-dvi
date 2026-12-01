// Drives the Christmas scene on the PC, see common/host
//
// watch - nobody touches the buttons
// skip  - presses right every 300 frames, going through the carols
// snow  - presses up twice, then down four times, a second apart
// sleigh - sends the sleigh off at frame 100
//
// Each prints when a reindeer starts and stops grazing.
#include <stdio.h>
#include <string.h>
#include "host.h"

uint32_t xm_carol(void);
uint32_t xm_snow_level(void);
int32_t xm_deer_x(uint32_t i);
int32_t xm_deer_speed(uint32_t i);
bool xm_deer_grazing(uint32_t i);
void xm_sleigh_go(void);

#define BIT_R 2
#define BIT_U 4
#define BIT_D 8

uint32_t host_input(uint32_t f) {
	if (!strcmp(host_mode, "skip") && f % 300 == 150) return BIT_R;
	if (!strcmp(host_mode, "snow") && f % 60 == 30) {
		const uint32_t k = f / 60;
		if (k < 2) return BIT_U;
		if (k < 6) return BIT_D;
	}
	return 0;
}

void host_frame(uint32_t frame, uint32_t sprites) {
	if (!strcmp(host_mode, "sleigh") && frame == 100) xm_sleigh_go();
	// When each reindeer starts and stops grazing
	static bool grazing[3];
	for (uint32_t i = 0; i < 3; ++i) {
		if (xm_deer_grazing(i) != grazing[i]) {
			grazing[i] = !grazing[i];
			printf("%6u deer %u %s grazing at %d\n", frame, i, grazing[i] ? "starts" : "stops", xm_deer_x(i));
		}
	}
	if (frame % 300 == 0) {
		printf("%6u carol %u snow %u sprites %3u deer", frame, xm_carol(), xm_snow_level(), sprites);
		for (uint32_t i = 0; i < 3; ++i) printf(" %5d@%3d", xm_deer_x(i), xm_deer_speed(i));
		printf("\n");
	}
}
