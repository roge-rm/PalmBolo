// Logical Palm coordinates, shared with the menu geometry checks.
#ifndef FRONTLAYOUT_H
#define FRONTLAYOUT_H
#include "resource.h"

typedef struct FrontButton {
	int x, y, w, h;
} FrontButton;

// Centre the buttons between the title picture and the version number.
static __inline__ void front_title_button(int height, int count, int i, FrontButton *b)
{
	int space = height - 112 - 12;
	int rows = space >= count * 20 ? count : 2;
	int row = i, step;
	if (rows == 2) {
		// Without Resume, New game spans both columns.
		int slot = i + 4 - count;
		row = slot / 2;
		b->w = count == 3 && !i ? 152 : 74;
		b->x = b->w == 74 && slot % 2 ? 82 : 4;
		b->h = 14;
	} else {
		b->x = 27;
		b->w = 106;
		b->h = 16;
	}
	step = (space + b->h) / (rows + 1);
	if (step < b->h + 4) step = b->h + 4;
	b->y = 112 + (space - b->h - (rows - 1) * step) / 2 + row * step;
}

static __inline__ int front_shift(int form, int y, int height)
{
	int extra = height > 160 ? height - 160 : 0;
	if (form == NewGameForm)
		return extra >= 50 ? extra / 2 + (y >= 78 ? 20 : 4) : extra / 4;
	if (form == SettingsForm) return extra / 4;
	return 0;
}

static __inline__ int front_map_size(int height) { return height >= 210 ? 96 : 64; }
static __inline__ int front_map_list_y(int height) { return height >= 210 ? 130 : 96; }
static __inline__ int front_lobby_y(int height) { return height >= 198 ? 72 : 38; }
static __inline__ int front_lobby_row(int height)
{
	return height >= 198 ? (height - 34 - 72) / 8 : 11;
}
static __inline__ int front_results_y(int height) { return height >= 210 ? 63 : 41; }
static __inline__ int front_results_row(int height) { return height >= 210 ? 15 : 11; }
#endif
