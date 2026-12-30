#include "mapthumb.h"

static const char magic[] = "BMAPBOLO";

static int next(MapSource *s)
{
	if (s->pos == s->n) {
		if (s->eof) return -1;
		s->n = (uint16_t)s->fill(s->ctx, s->buf, sizeof(s->buf));
		s->pos = 0;
		if (!s->n) { s->eof = 1; return -1; }
	}
	return s->buf[s->pos++];
}

static int bytes(MapSource *s, uint8_t *p, int n)
{
	int v;
	while (n--) {
		v = next(s);
		if (v < 0) return 0;
		*p++ = (uint8_t)v;
	}
	return 1;
}

static uint8_t colour(uint8_t terrain)
{
	if (terrain >= TERRAIN_MINE_FIRST) terrain -= TERRAIN_MINE_ADD;
	switch (terrain) {
	case TERRAIN_RIVER: case TERRAIN_BOAT: return THUMB_WATER;
	case TERRAIN_FOREST: return THUMB_FOREST;
	case TERRAIN_ROAD: return THUMB_ROAD;
	case TERRAIN_BUILDING: case TERRAIN_HALFBUILDING: return THUMB_WALL;
	default: return THUMB_LAND;
	}
}

// Higher-valued features survive reduction. Check the crop in case
// the source changed between reads.
static int put(uint8_t *p, int x, int y, int shift, uint8_t v)
{
	if (!p) return 1;
	if (x < 0 || y < 0 || (x >> shift) >= MAP_THUMB_SIZE ||
	    (y >> shift) >= MAP_THUMB_SIZE) return 0;
	p += (y >> shift) * MAP_THUMB_SIZE + (x >> shift);
	if (*p < v) *p = v;
	return 1;
}

static int decode(MapSource *s, uint8_t *p, int left, int top, int shift)
{
	uint8_t h[12], item[6];
	int i, j, v, x, end, state, remain, half, nib, last;
	if (p) for (i = 0; i < MAP_THUMB_SIZE * MAP_THUMB_SIZE; i++) p[i] = THUMB_SEA;
	if (!bytes(s, h, 12)) return MAP_ERR_SHORT;
	for (i = 0; i < 8; i++) if (h[i] != magic[i]) return MAP_ERR_HEADER;
	if (h[8] != 1) return MAP_ERR_VERSION;
	if (h[9] > MAP_MAX_PILLS || h[10] > MAP_MAX_BASES || h[11] > MAP_MAX_STARTS)
		return MAP_ERR_COUNTS;
	for (i = 0; i < 3; i++) for (j = 0; j < h[9 + i]; j++) {
		if (!bytes(s, item, i == 0 ? 5 : i == 1 ? 6 : 3)) return MAP_ERR_SHORT;
		if (i < 2 && !put(p, item[0] - left, item[1] - top, shift,
		                  i == 0 ? THUMB_PILL : THUMB_BASE)) return MAP_ERR_DATA;
	}
	for (;;) {
		v = next(s);
		if (v < 0) return MAP_OK;
		h[0] = (uint8_t)v;
		if (!bytes(s, h + 1, 3)) return MAP_ERR_SHORT;
		if (h[0] == 4 && h[1] == 255 && h[2] == 255 && h[3] == 255) return MAP_OK;
		if (h[0] < 4 || h[2] > h[3]) return MAP_ERR_RUN;
		x = h[2]; end = h[3]; state = remain = last = 0;
		for (i = 4; i < h[0]; i++) {
			v = next(s);
			if (v < 0) return MAP_ERR_SHORT;
			for (half = 0; half < 2; half++) {
				nib = half ? v & 15 : v >> 4;
				last = state == 0;
				if (!state) {
					remain = nib < 8 ? nib + 1 : nib - 6;
					state = nib < 8 ? 1 : 2;
				} else {
					j = state == 1 ? 1 : remain;
					if (x + j > end) return MAP_ERR_DATA;
					while (j--) {
						if (!put(p, x - left, h[1] - top, shift, colour((uint8_t)nib)))
							return MAP_ERR_DATA;
						x++;
						remain--;
					}
					if (!remain) state = 0;
				}
			}
		}
		if (x != end || (state && !last)) return MAP_ERR_DATA;
	}
}

int map_thumb(MapSource *s, uint8_t *p)
{
	return decode(s, p, 0, 0, 2);
}

int map_thumb_detail(MapSource *s, uint8_t *p)
{
	MapThumbBox box;
	if (!p) return MAP_OK;
	map_thumb_bounds(p, &box);
	if (box.size > MAP_THUMB_SIZE / 2) return MAP_OK;
	s->pos = s->n = s->eof = 0;
	// Each cell of the first pass covers four map squares on each axis.
	return decode(s, p, box.left * 4, box.top * 4, box.size <= MAP_THUMB_SIZE / 4 ? 0 : 1);
}
