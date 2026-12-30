// Bottom-up DIB shared by the map, text and controls.
#include <string.h>
#include "render.h"
#include "mapstore.h"
#include "mapthumb.h"
#include "util.h"
#include "tilepick.h"
#include "art.h"

#ifdef SH3
typedef uint8_t Pixel;
#define CLEAR_PIXEL 4
#define INK 3
#define PAPER 0
#define WIDTH 640
#define HEIGHT 240
#else
typedef uint16_t Pixel;
#define CLEAR_PIXEL 0xf81f
#define INK 0
#define PAPER 0xffff
static int bufferWidth, bufferHeight;
#define WIDTH bufferWidth
#define HEIGHT bufferHeight
#endif
#include "ce_art.h"

#ifdef SH3
// Four pairs for even x, three inner pairs and the end pixels for odd x.
static uint8_t packed[sizeof(terrain8)/sizeof(terrain8[0])][8][9];

static void pack_tiles(void)
{
	int i, j, k;
	for (i = 0; i < (int)(sizeof(terrain8)/sizeof(terrain8[0])); i++) {
		for (j = 0; j < 8; j++) {
			const Pixel *s = terrain8[i] + j*8;
			uint8_t *d = packed[i][j];
			for (k = 0; k < 4; k++) d[k] = (s[k*2] << 4) | s[k*2+1];
			d[4] = s[0];
			for (k = 0; k < 3; k++) d[k+5] = (s[k*2+1] << 4) | s[k*2+2];
			d[8] = s[7] << 4;
		}
	}
}
#endif

static HDC memory;
static HBITMAP bitmap;
static HGDIOBJ previous;
static Pixel *pixels;

void render_close(void)
{
	if (previous) SelectObject(memory, previous);
	if (memory) DeleteDC(memory);
	if (bitmap) DeleteObject(bitmap);
	memory = NULL;
	bitmap = NULL;
	previous = NULL;
	pixels = NULL;
}

int render_init(void)
{
	struct {
		BITMAPINFOHEADER header;
		RGBQUAD palette[16];
	} info;
	HDC dc;
#ifdef SH3
	int i;
	pack_tiles();
#else
	DWORD masks[3] = {0xf800, 0x07e0, 0x001f};
	bufferWidth = GetSystemMetrics(SM_CXSCREEN);
	bufferHeight = GetSystemMetrics(SM_CYSCREEN);
#ifdef WIN32_PLATFORM_PSPC
	// Keep the same bitmap when the user rotates the display.
	if (bufferHeight > bufferWidth) bufferWidth = bufferHeight;
	else bufferHeight = bufferWidth;
#endif
	bufferWidth = (bufferWidth + 1) & ~1;
#endif
	memset(&info, 0, sizeof(info));
	info.header.biSize = sizeof(info.header);
	info.header.biWidth = WIDTH;
	info.header.biHeight = HEIGHT;
	info.header.biPlanes = 1;
#ifdef SH3
	for (i = 0; i < 4; i++) {
		RGBQUAD *q = &info.palette[i];
		q->rgbRed = q->rgbGreen = q->rgbBlue = (BYTE)(255 - i * 85);
	}
	info.header.biBitCount = 4;
	info.header.biCompression = BI_RGB;
#else
	memcpy(info.palette, masks, sizeof(masks));
	info.header.biBitCount = 16;
	info.header.biCompression = BI_BITFIELDS;
#endif
	info.header.biSizeImage = WIDTH * HEIGHT * (info.header.biBitCount / 4) / 2;
	bitmap = CreateDIBSection(NULL, (const BITMAPINFO *)&info, DIB_RGB_COLORS,
		(void **)&pixels, NULL, 0);
	dc = GetDC(NULL);
	if (dc) {
		memory = CreateCompatibleDC(dc);
		ReleaseDC(NULL, dc);
	}
	if (memory && bitmap && pixels) previous = SelectObject(memory, bitmap);
	if (previous) return 1;
	render_close();
	return 0;
}

#ifdef SH3
#define STRIDE (WIDTH / 2)
#define PUT(row,x,c) do { \
	Pixel *p_ = (row) + ((x) >> 1); \
	*p_ = (Pixel)(((x) & 1) ? (*p_ & 0xf0) | (c) : (*p_ & 15) | ((c) << 4)); \
} while (0)
#else
#define STRIDE WIDTH
#define PUT(row,x,c) ((row)[x] = (Pixel)(c))
#endif
#define ROW(y) (pixels + (HEIGHT - 1 - (y)) * STRIDE)

void render_present(HDC dc, int width, int height)
{
	if (width > WIDTH) width = WIDTH;
	if (height > HEIGHT) height = HEIGHT;
	BitBlt(dc, 0, 0, width, height, memory, 0, 0, SRCCOPY);
}

// The forms and map preview use the TX palette and Palm four-grey shades.
#ifdef SH3
static const Pixel colours[] = {
	INK, PAPER, 1, 2, INK, INK, INK, INK,
	INK, PAPER, INK, PAPER, 1, 2, 2
};
static const Pixel thumbColours[THUMB_COLOURS] = {1, 1, PAPER, 2, PAPER, INK, INK, INK};
#else
static const Pixel colours[] = {
	INK, PAPER, 0xCE59, 0x630C, 0xD800, 0x04A0, 0x04DE, 0xFE8D,
	0x2104, 0xDEFB, 0x4228, 0xFFF9, 0xFE6C, 0x6326, 0x9CCC
};
static const Pixel thumbColours[THUMB_COLOURS] = {
	0x3333, 0x667F, 0x9E6C, 0x3326, 0xFFF9, 0x73AE, 0xFE66, 0x2104
};
#endif

void draw_rect(int x, int y, int w, int h, int shade)
{
	int end = x+w;
#ifndef SH3
	int i;
#endif
	Pixel colour = colours[shade];
	if (x < 0) x = 0;
	if (end > WIDTH) end = WIDTH;
	if (end <= x) return;
	if (y+h > HEIGHT) h = HEIGHT-y;
	for (; h > 0; h--, y++) {
		Pixel *row;
		if (y < 0) continue;
		row = ROW(y);
#ifdef SH3
		if (x & 1) PUT(row, x, colour);
		if (end & 1) PUT(row, end-1, colour);
		memset(row + (x+1)/2, colour * 17, end/2 - (x+1)/2);
#else
		if (shade < 2) memset(row+x, colour & 255, (end-x)*sizeof(Pixel));
		else for (i = x; i < end; i++) row[i] = colour;
#endif
	}
}

// Five columns per glyph, top pixel in bit zero, descenders in bit seven.
static const uint8_t glyphs[][5] = {
	{0,0,0,0,0},{0,0,95,0,0},{0,7,0,7,0},{20,127,20,127,20},
	{36,42,127,42,18},{35,19,8,100,98},{54,73,86,32,80},{0,0,7,0,0},
	{0,28,34,65,0},{0,65,34,28,0},{20,8,62,8,20},{8,8,62,8,8},
	{0,64,48,0,0},{8,8,8,8,8},{0,96,96,0,0},{32,16,8,4,2},
	{62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
	{24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},
	{54,73,73,73,54},{38,73,73,73,62},{0,54,54,0,0},{0,64,54,0,0},
	{8,20,34,65,0},{20,20,20,20,20},{0,65,34,20,8},{2,1,81,9,6},
	{62,65,93,85,30},{126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},
	{127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},
	{127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},
	{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},
	{127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},
	{1,1,127,1,1},{63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},
	{99,20,8,20,99},{3,4,120,4,3},{97,81,73,69,67},{0,127,65,65,0},
	{2,4,8,16,32},{0,65,65,127,0},{4,2,1,2,4},{64,64,64,64,64},
	{0,1,2,0,0},{32,84,84,84,120},{127,72,68,68,56},{56,68,68,68,40},
	{56,68,68,72,127},{56,84,84,84,88},{8,126,9,1,2},{24,164,164,164,124},
	{127,8,4,4,120},{0,68,125,64,0},{64,128,132,125,0},{127,16,40,68,0},
	{0,1,63,64,64},{124,4,120,4,120},{124,8,4,4,120},{56,68,68,68,56},
	{252,36,36,36,24},{24,36,36,36,252},{124,8,4,4,8},{72,84,84,84,36},
	{4,63,68,64,32},{60,64,64,32,124},{28,32,64,32,28},{60,64,56,64,60},
	{68,40,16,40,68},{28,160,160,160,124},{68,100,84,76,68},{8,54,65,65,0},
	{0,0,127,0,0},{0,65,65,54,8},{8,4,8,16,8}
};

void draw_label(int x, int y, const char *text, int scale, int ink, int paper)
{
	int i, j, k, w = 0;
	if (scale < 1 || scale > 4 || x < 0 || y < 0 || y + 8 * scale > HEIGHT) return;
	while (*text && x + w + 6 * scale <= WIDTH) {
		int ch = *text++;
		if (ch < 32 || ch > 126) ch = '?';
		for (j = 0; j < 8 * scale; j++) {
			Pixel *row = ROW(y+j);
			int bit = 1 << (j / scale);
			for (i = 0; i < 6; i++) {
				Pixel colour = i < 5 && (glyphs[ch - 32][i] & bit) ? colours[ink] : colours[paper];
				for (k = 0; k < scale; k++) PUT(row, x + w + i * scale + k, colour);
			}
		}
		w += 6 * scale;
	}
}

void draw_text(int x, int y, const char *text, int scale)
{
	draw_label(x, y, text, scale, 1, 0);
}

void draw_thumb(int x, int y, int size, const uint8_t *thumb)
{
	MapThumbBox box;
	int edge[MAP_THUMB_SIZE+1];
	int u, v, i, j;
	if (!thumb || x < 0 || y < 0 || size <= 0 || size > WIDTH-x || size > HEIGHT-y) return;
	map_thumb_bounds(thumb, &box);
	for (i = 0; i <= box.size; i++) edge[i] = i * size / box.size;
	for (v = 0; v < box.size; v++) {
		const uint8_t *src = thumb + (box.top + v) * MAP_THUMB_SIZE + box.left;
		for (j = edge[v]; j < edge[v+1]; j++) {
			Pixel *row = ROW(y+j);
			for (u = 0; u < box.size; u++) {
				Pixel colour = thumbColours[src[u]];
				for (i = edge[u]; i < edge[u+1]; i++) PUT(row, x+i, colour);
			}
		}
	}
}

// Extend the outer strips of grass and road across a wide banner.
void draw_title(int x, int y, int w, int h)
{
	int i, j, art = h*320/222;
	uint16_t columns[1024];
	if (x < 0 || y < 0 || w <= 0 || h <= 0 || w > 1024 ||
	    x+w > WIDTH || y+h > HEIGHT) return;
	for (i = 0; i < w; i++) {
		int u = (i + (art-w)/2) * 320 / art;
		if (u < 0) u &= 15;
		if (u >= 320) u = 304 + (u & 15);
		columns[i] = (uint16_t)u;
	}
	for (j = 0; j < h; j++) {
		Pixel *row = ROW(y+j);
		int v = j*222/h;
		const uint16_t *ids = titleMap[v/4];
		for (i = 0; i < w; i++) {
			int u = columns[i];
			PUT(row, x+i, titleCells[ids[u/4]][(v&3)*4+(u&3)]);
		}
	}
}

static int viewWidth, viewHeight, tile, left, top;

static int centre(GameState *g, int player, int w, int h, int gameScale)
{
	int t = game_tank_of(g, (uint8_t)player);
	if (t < 0) t = 0;
	viewWidth = w;
	viewHeight = h;
	if (w < 256 || h < 256) tile = 8;
	else if (gameScale == 1 || gameScale == 2) tile = 16 * gameScale;
	else tile = 16 * game_default_scale(w,h);
	left = (g->tanks[t].x * tile >> 8) - w / 2;
	top = (g->tanks[t].y * tile >> 8) - h / 2;
	return t;
}

static void blit(int id, int sprite, int x, int y, int size, int w, int h)
{
	int i, j, x0, y0, x1, y1;
	const Pixel *src;
	if (x <= -size || y <= -size || x >= w || y >= h) return;
	x0 = x < 0 ? -x : 0;
	y0 = y < 0 ? -y : 0;
	x1 = x + size > w ? w - x : size;
	y1 = y + size > h ? h - y : size;
#ifdef SH3
	if (!sprite && size == 8 && !x0 && x1 == 8) {
		Pixel *d = ROW(y + y0) + (x >> 1);
		for (j = y0; j < y1; j++) {
			const uint8_t *s = packed[id][j];
			if (x & 1) {
				d[0] = (d[0] & 0xf0) | s[4];
				d[1] = s[5]; d[2] = s[6]; d[3] = s[7];
				d[4] = (d[4] & 15) | s[8];
			} else {
				d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
			}
			if (j+1 < y1) d -= STRIDE;
		}
		return;
	}
#endif
	if (size == 8) src = sprite ? sprites8[id] : terrain8[id];
	else src = sprite ? sprites16[id] : terrain16[id];
	for (j = y0; j < y1; j++) {
		Pixel *row = ROW(y + j);
		const Pixel *s = src + (size == 32 ? (j >> 1) * 16 : j * size);
#ifndef SH3
		if (!sprite && size != 32) {
			memcpy(row + (x + x0), s + x0, (x1 - x0) * sizeof(Pixel));
			continue;
		}
#endif
		for (i = x0; i < x1; i++) {
			Pixel c = s[size == 32 ? i >> 1 : i];
			if (!sprite || c != CLEAR_PIXEL) PUT(row, x + i, c);
		}
	}
}

static void cell(int id, int sprite, int x, int y)
{
	blit(id, sprite, x, y, tile, viewWidth, viewHeight);
}

void draw_icon(int x, int y, int size, int index)
{
	static const int ids[] = {
		AS_ICON_ARMOUR, AS_ICON_SHELL, AS_ICON_MINE, AS_ICON_TREE, AS_ICON_PILL,
		AS_ICON_TREE, AS_ICON_ROAD, AS_ICON_WALL, AS_ICON_PILL, AS_ICON_MINE,
		AS_ICON_NEAR, AS_ICON_FAR, AS_ICON_MANIN, AS_ICON_MANOUT, AS_ICON_MANBACK, AS_ICON_PARA
	};
	if (index < 0 || index >= (int)(sizeof(ids) / sizeof(ids[0]))) return;
	if (size == 8 || size == 16 || size == 32) blit(ids[index], 1, x, y, size, WIDTH, HEIGHT);
}

static int offset(int world, int origin)
{
	int span = 256 * tile;
	return (((world * tile >> 8) - origin + span / 2) & (span - 1)) - span / 2;
}

static void sprite(int id, int x, int y)
{
	cell(id, 1, offset(x, left) - tile / 2, offset(y, top) - tile / 2);
}

static int owner(GameState *g, int who, int player)
{
	int kind = game_owner_kind(g, (uint8_t)who, (uint8_t)player);
	return kind == OWN_SELF ? 0 : kind == OWN_ALLY ? 1 : 2;
}

static void ground(GameState *g)
{
	MapInfo *m = &g->map;
	int x, y, i;
	for (y = -(top & (tile - 1)); y < viewHeight; y += tile) {
		uint8_t ty = (uint8_t)((y + top) / tile);
		for (x = -(left & (tile - 1)); x < viewWidth; x += tile) {
			uint8_t tx = (uint8_t)((x + left) / tile);
			uint8_t n[8], t = mapstore_get(tx, ty);
			int mine = t >= TERRAIN_MINE_FIRST && t <= TERRAIN_MINE_LAST;
			if (mine) t -= TERRAIN_MINE_ADD;
			if (tile_has_variants(t)) {
				tile_neighbours(mapstore_row(ty - 1), mapstore_row(ty), mapstore_row(ty + 1), tx, n);
				if (tile_bases_matter(t)) for (i = 0; i < m->numBases; i++) {
					MapBase *b = &m->bases[i];
					int dx = (int8_t)(b->x - tx), dy = (int8_t)(b->y - ty);
					if (b->active && dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1 && (dx || dy))
						n[dy < 0 ? TP_A + dx : dy > 0 ? TP_B + dx : dx < 0 ? TP_L : TP_R] = TERRAIN_ROAD;
				}
			}
			cell(tile_pick(t, n), 0, x, y);
			if (mine && game_mine_shown(g, tx, ty)) cell(AS_MINE, 1, x, y);
		}
	}
}

#ifdef SH3
// Compare the rows above and below too. They affect roads and shorelines.
static void background(GameState *g)
{
	static uint32_t saved[HEIGHT][STRIDE/4];
	static uint8_t rows[HEIGHT/8+3][256], seen[HEIGHT/8+3][32];
	static int oldLeft, oldTop, oldWidth, oldHeight, hidden, numBases;
	static MapBase bases[MAP_MAX_BASES];
	MapInfo *m = &g->map;
	int first = (top - (top & 7)) / 8 - 1;
	int count = ((top & 7) + viewHeight + 7) / 8 + 2;
	int same = oldWidth == viewWidth && oldHeight == viewHeight &&
		hidden == g->hiddenMines && numBases == m->numBases;
	int i, j;
	if (oldLeft != left || oldTop != top) {
		// Skip saving while the camera scrolls.
		oldLeft = left; oldTop = top;
		oldWidth = 0;
		ground(g);
		return;
	}
	for (i = 0; same && i < m->numBases; i++) {
		MapBase *b = m->bases+i;
		same = bases[i].x == b->x && bases[i].y == b->y && bases[i].active == b->active;
	}
	for (i = 0; i < count; i++) {
		uint8_t y = (uint8_t)(first+i);
		const uint8_t *row = mapstore_row(y);
		const uint8_t *flags = mapstore_flags(MS_SEEN)+32*y;
		if (!same || memcmp(rows[i], row, 256) || (hidden && memcmp(seen[i], flags, 32))) {
			same = 0;
			memcpy(rows[i], row, 256);
			if (g->hiddenMines) memcpy(seen[i], flags, 32);
		}
	}
	if (!same) {
		oldWidth = viewWidth; oldHeight = viewHeight;
		hidden = g->hiddenMines;
		numBases = m->numBases;
		memcpy(bases, m->bases, numBases * sizeof(MapBase));
		ground(g);
	}
	// DIB rows are word aligned. Copy complete words and preserve the panel edge.
	for (i = 0; i < viewHeight; i++) {
		uint32_t *d = (uint32_t *)ROW(i), *s = saved[i];
		if (!same) {
			uint32_t *swap = s;
			s = d; d = swap;
		}
		for (j = 0; j < viewWidth/8; j++) d[j] = s[j];
		if (viewWidth & 7) {
			uint8_t *out = (uint8_t *)d, *in = (uint8_t *)s;
			for (j *= 4; j < viewWidth/2; j++) out[j] = in[j];
			if (viewWidth & 1) out[j] = (out[j] & 15) | (in[j] & 0xf0);
		}
	}
}
#endif

static void terrain(GameState *g, int player)
{
	MapInfo *m = &g->map;
	int i;
#ifdef SH3
	background(g);
#else
	ground(g);
#endif
	for (i = 0; i < m->numStarts; i++)
		cell(AT_START, 0, offset(m->starts[i].x << 8, left), offset(m->starts[i].y << 8, top));
	for (i = 0; i < m->numBases; i++) {
		MapBase *b = &m->bases[i];
		int id = b->owner == MAP_NEUTRAL ? AT_BASE_NEUTRAL : AT_BASE_OWN + owner(g, b->owner, player);
		if (b->active) cell(id, 0, offset(b->x << 8, left), offset(b->y << 8, top));
	}
	for (i = 0; i < m->numPills; i++) {
		MapPill *p = &m->pills[i];
		int a = p->armour, stage = a >= R_PILL_MAX_ARMOUR ? 0 : a >= 10 ? 1 : a >= 5 ? 2 : 3;
		int id = a ? AT_PILL_OWN_0 + 4 * owner(g, p->owner, player) + stage : AT_PILL_DEAD;
		if (p->active && !p->inTank) cell(id, 0, offset(p->x << 8, left), offset(p->y << 8, top));
	}
}

#ifdef SH3
// A bar, plus or cross above each tank on four-shade LCDs.
static void tank_mark(Tank *t, int kind)
{
	int x = offset(t->x, left), y = offset(t->y, top) - tile / 2 - 3;
	int i, j;
	for (j = -2; j <= 2; j++) for (i = -2; i <= 2; i++) {
		int mark = kind == 0 ? j == 0 : kind == 1 ? i == 0 || j == 0 : i == j || i == -j;
		if (x + i < 0 || x + i >= viewWidth || y + j < 0 || y + j >= viewHeight) continue;
		if (i == -2 || i == 2 || j == -2 || j == 2) mark = 0;
		PUT(ROW(y + j), x + i, (mark ? INK : PAPER));
	}
}
#endif

// Keep the target visible through the centre of the outlined ring.
static void sight(int x, int y)
{
	int i, j, r = tile / 4 + 1;
	for (j = -r-1; j <= r+1; j++) for (i = -r-1; i <= r+1; i++) {
		int d = i*i + j*j;
		if (x+i < 0 || x+i >= viewWidth || y+j < 0 || y+j >= viewHeight) continue;
		if (d > (r+1)*(r+1) || d <= (r-2)*(r-2)) continue;
		PUT(ROW(y+j), x+i, (d > (r-1)*(r-1) && d <= r*r ? PAPER : INK));
	}
}

// Move the camera just far enough to fit the outer edge of the ring.
static int fit_sight(int pos, int size, int *origin)
{
	int edge = tile / 4 + 2;
	int last = size - 1 - edge;
	int fit = pos < edge ? edge : pos > last ? last : pos;
	*origin += pos - fit;
	return fit;
}

void render_game(int w, int h, GameState *g, int player, int gameScale)
{
	int i, vt, visible, sx = 0, sy = 0;
	Tank *k;
	if (w > WIDTH || h > HEIGHT || w <= 0 || h <= 0) return;
	vt = centre(g, player, w, h, gameScale);
	k = &g->tanks[vt];
	visible = !k->destroyed && k->showSight;
	if (visible) {
		uint16_t wx, wy;
		game_gunsight(g, (uint8_t)vt, &wx, &wy);
		sx = offset(wx + 128, left);
		sy = offset(wy + 128, top);
		if (gameScale == 2) {
			sx = fit_sight(sx, w, &left);
			sy = fit_sight(sy, h, &top);
		}
	}
	terrain(g, player);
	for (i = 0; i < g->numExpl; i++) {
		int f = R_EXPLOSION_START - g->expl[i].frame;
		sprite(AS_EXPL_0 + (f < 0 ? 0 : f > 7 ? 7 : f), g->expl[i].x, g->expl[i].y);
	}
	for (i = 0; i < g->numTkExpl; i++)
		sprite(AS_TKEXPL, g->tkExpl[i].x, g->tkExpl[i].y);
	for (i = 0; i <= g->numTanks; i++) {
		Tank *t = i == g->numTanks ? k : &g->tanks[i];
		if (!t->destroyed && i != vt) {
			int kind = owner(g, t->player, player);
			sprite(AS_TANK_OWN_0 + kind * 32 + (t->boat ? 16 : 0) + util_dir16(t->angle), t->x, t->y);
#ifdef SH3
			tank_mark(t, kind);
#endif
		}
	}
	for (i = 0; i < g->numTanks; i++) {
		Builder *b = &g->men[i];
		if (!b->inTank) sprite(b->isDead || b->frame == LGM_HELICOPTER_FRAME ?
			AS_PARA : AS_MAN_0 + b->frame % 3, b->x, b->y);
	}
	for (i = 0; i < g->numShells; i++)
		sprite(AS_SHELL_0 + util_dir16(g->shells[i].angle), g->shells[i].x, g->shells[i].y);
	if (visible) sight(sx, sy);
}

#ifdef SH3
static const Pixel overview[] = {3, 1, 0, 0, 2, 2, 0, 0, 3, 1};
#define SEA 1
#define HERE 0
#define MARK PAPER
#else
static const Pixel overview[] = {0x99e0, 0x04d3, 0x73c0, 0x73c0, 0xbdf7,
	0x01a0, 0x73c0, 0x0420, 0x99e0, 0x04d3};
#define SEA 0x0193
#define HERE 0xffe0
#define MARK 0xf800
#endif

static void marker(int x, int y, int r, Pixel colour)
{
	int i, j;
	for (j = y - r; j <= y + r; j++)
		if (j >= 0 && j < viewHeight)
			for (i = x - r; i <= x + r; i++)
				if (i >= 0 && i < viewWidth) PUT(ROW(j), i, colour);
}

// A square for a base and a cross for a pillbox, each with a dark rim.
static void objective(int x, int y, int r, int pill)
{
	int i, j, a = r / 2;
	marker(x, y, r+1, INK);
	if (!pill) {
		marker(x, y, r, PAPER);
		return;
	}
	for (j = -r; j <= r; j++) {
		if (y+j < 0 || y+j >= viewHeight) continue;
		for (i = -r; i <= r; i++)
			if (x+i >= 0 && x+i < viewWidth &&
			    ((i >= -a && i <= a) || (j >= -a && j <= a)))
				PUT(ROW(y+j), x+i, MARK);
	}
}

// Show the player's share of the bases and deployed pillboxes in the margins.
static void tally(int marginX, int marginY, int s, int pill, int owned, int total)
{
	int x, y, n = 0;
	char score[6];
	const char *label = pill ? "Your pills" : "Your bases";
	if (owned >= 10) score[n++] = '1';
	score[n++] = '0' + owned % 10;
	score[n++] = '/';
	if (total >= 10) score[n++] = '1';
	score[n++] = '0' + total % 10;
	score[n] = 0;
	if (marginX >= 72*s) {
		x = pill ? viewWidth - marginX/2 : marginX/2;
		y = viewHeight/2;
		objective(x, y-20*s, 3*s, pill);
		draw_text(x-30*s, y-6*s, label, s);
		draw_text(x-3*n*s, y+8*s, score, s);
	} else if (marginY >= 12*s && viewWidth >= 120*s) {
		x = viewWidth/2;
		y = pill ? viewHeight - marginY/2 : marginY/2;
		objective(x-50*s, y, 3*s, pill);
		draw_text(x-40*s, y-4*s, label, s);
		draw_text(x+26*s, y-4*s, score, s);
	}
}

typedef struct MapBox {
	int left, top, right, bottom;
} MapBox;

static void include_point(MapBox *b, int x, int y)
{
	if (x < b->left) b->left = x;
	if (y < b->top) b->top = y;
	if (x > b->right) b->right = x;
	if (y > b->bottom) b->bottom = y;
}

static void island_bounds(MapBox *box, MapInfo *m, Tank *t)
{
	int i, j;
	box->left = box->right = t->x >> 8;
	box->top = box->bottom = t->y >> 8;
	for (i = 0; i < m->numStarts; i++)
		if (m->starts[i].active) include_point(box, m->starts[i].x, m->starts[i].y);
	for (i = 0; i < m->numBases; i++)
		if (m->bases[i].active) include_point(box, m->bases[i].x, m->bases[i].y);
	for (i = 0; i < m->numPills; i++)
		if (m->pills[i].active && !m->pills[i].inTank)
			include_point(box, m->pills[i].x, m->pills[i].y);
	// Only the first and last land squares on a row can enlarge the box.
	for (j = 0; j < 256; j++) {
		const uint8_t *row = mapstore_row(j);
		int end = j < box->top || j > box->bottom ? 256 : box->left;
		for (i = 0; i < end && row[i] == TERRAIN_DEEP_SEA; i++) {}
		if (i == 256) continue;
		if (i < end) include_point(box, i, j);
		for (i = 255; i > box->right && row[i] == TERRAIN_DEEP_SEA; i--) {}
		if (i > box->right) include_point(box, i, j);
	}
}

void render_overview(int w, int h, GameState *g, int player)
{
	MapBox box;
	int16_t column[1024];
	int scale = w >= 400 && h >= 400 ? 2 : 1;
	int i, j, vt, r, px, py, x, y, bw, bh, mw, mh;
	int bases = 0, pills = 0, ownBases = 0, ownPills = 0;
	if (w > WIDTH || h > HEIGHT || w <= 0 || h <= 0) return;
	vt = centre(g, player, w, h, 0);
	island_bounds(&box, &g->map, &g->tanks[vt]);
	// Keep three squares of sea around the coast, even on full-size maps.
	bw = box.right - box.left + 7;
	bh = box.bottom - box.top + 7;
	box.left -= 3;
	box.top -= 3;
	mw = w >= 2*h && w > 144*scale ? w - 144*scale : w;
	if (mw > 1024) mw = 1024;
	mh = h;
	if (mw*bh > mh*bw) mw = mh*bw/bh;
	else mh = mw*bh/bw;
	if (!mw || !mh) return;
	x = (w - mw)/2;
	y = (h - mh)/2;
	draw_rect(0, 0, w, h, 0);
	for (i = 0; i < mw; i++) column[i] = box.left + (2*i+1)*bw/(2*mw);
	for (j = 0; j < mh; j++) {
		Pixel *row = ROW(y + j);
		int ty = box.top + (2*j+1)*bh/(2*mh);
		const uint8_t *src = ty >= 0 && ty < 256 ? mapstore_row(ty) : NULL;
		for (i = 0; i < mw; i++) {
			uint8_t t = src && (unsigned)column[i] < 256 ? src[column[i]] : TERRAIN_DEEP_SEA;
			if (t >= TERRAIN_MINE_FIRST && t <= TERRAIN_MINE_LAST) t -= TERRAIN_MINE_ADD;
			PUT(row, x + i, (t < 10 ? overview[t] : SEA));
		}
	}
	r = 1 + (w < h ? w : h) / 256;
	for (i = 0; i < g->map.numBases; i++) {
		MapBase *b = &g->map.bases[i];
		if (!b->active) continue;
		bases++;
		if (b->owner == player) ownBases++;
		objective(x + (2*(b->x-box.left)+1)*mw/(2*bw), y + (2*(b->y-box.top)+1)*mh/(2*bh), r, 0);
	}
	for (i = 0; i < g->map.numPills; i++) {
		MapPill *p = &g->map.pills[i];
		if (!p->active || p->inTank) continue;
		pills++;
		if (p->owner == player) ownPills++;
		objective(x + (2*(p->x-box.left)+1)*mw/(2*bw), y + (2*(p->y-box.top)+1)*mh/(2*bh), r, 1);
	}
	px = x + (g->tanks[vt].x - box.left*256)*mw/(bw*256);
	py = y + (g->tanks[vt].y - box.top*256)*mh/(bh*256);
	marker(px, py, 2 * r + 1, INK);
	marker(px, py, 2 * r, HERE);
	marker(px, py, r - 1, INK);
	tally(x, y, scale, 0, ownBases, bases);
	tally(x, y, scale, 1, ownPills, pills);
}
