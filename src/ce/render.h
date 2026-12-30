#ifndef CE_RENDER_H
#define CE_RENDER_H

#include <windows.h>
#include "game.h"

// The first eight shades belong to the playfield and supply strip.
enum { UI_INK = 8, UI_PAPER, UI_DARK, UI_LIGHT, UI_GOLD, UI_OLIVE, UI_EDGE };

// Offer the choice on large windows. Pick the default from the playfield alone.
static __inline__ int game_scale_available(int w, int h)
{
	return w >= 400 && h >= 400;
}

static __inline__ int game_default_scale(int w, int h)
{
	return w >= 512 && h >= 512 ? 2 : 1;
}

int render_init(void);
void render_close(void);
void render_present(HDC dc, int width, int height);
void draw_title(int x, int y, int w, int h);
void draw_thumb(int x, int y, int size, const uint8_t *thumb);
void draw_text(int x, int y, const char *text, int scale);
void draw_label(int x, int y, const char *text, int scale, int ink, int paper);
void draw_rect(int x, int y, int w, int h, int shade);
void draw_icon(int x, int y, int size, int index);
// Zero picks the tile size automatically. Large windows can request 1x or 2x.
void render_game(int w, int h, GameState *g, int player, int gameScale);
void render_overview(int w, int h, GameState *g, int player);

#endif
