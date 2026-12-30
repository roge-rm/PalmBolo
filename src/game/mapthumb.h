// Read-only 64 by 64 map overview. No game or map-store state is touched.
#ifndef MAPTHUMB_H
#define MAPTHUMB_H
#include "map.h"
#define MAP_THUMB_SIZE 64
enum { THUMB_SEA, THUMB_WATER, THUMB_LAND, THUMB_FOREST, THUMB_ROAD,
       THUMB_WALL, THUMB_BASE, THUMB_PILL, THUMB_COLOURS };
// A null pixel buffer validates without drawing. Safe without app globals.
int map_thumb(MapSource *source, uint8_t *pixels);
// After map_thumb succeeds, rewind the fill callback's input. Redraw at
// finer detail if it fits, reusing the same source and pixel buffer.
int map_thumb_detail(MapSource *source, uint8_t *pixels);

typedef struct MapThumbBox {
	int left, top, size;
} MapThumbBox;

// Centre a square on the island with two cells of sea on each side where possible.
static __inline__ void map_thumb_bounds(const uint8_t *pixels, MapThumbBox *box)
{
	int left = MAP_THUMB_SIZE, top = MAP_THUMB_SIZE, right = -1, bottom = -1;
	int x, y, size;
	for (y = 0; y < MAP_THUMB_SIZE; y++) {
		for (x = 0; x < MAP_THUMB_SIZE; x++) {
			if (pixels[y * MAP_THUMB_SIZE + x] == THUMB_SEA) continue;
			if (x < left) left = x;
			if (x > right) right = x;
			if (y < top) top = y;
			if (y > bottom) bottom = y;
		}
	}
	size = 1 + (right-left > bottom-top ? right-left : bottom-top) + 4;
	if (right < 0 || size > MAP_THUMB_SIZE) size = MAP_THUMB_SIZE;
	x = (left + right + 1 - size) / 2;
	y = (top + bottom + 1 - size) / 2;
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	if (x + size > MAP_THUMB_SIZE) x = MAP_THUMB_SIZE - size;
	if (y + size > MAP_THUMB_SIZE) y = MAP_THUMB_SIZE - size;
	box->left = x;
	box->top = y;
	box->size = size;
}
#endif
