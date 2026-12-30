#include <stdio.h>
#include <assert.h>
#define WIN32_PLATFORM_PSPC 300
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define GetSystemMetrics(metric) ((metric) ? 800 : 480)
#include "../src/ce/render.c"

static GameState game;
static Pixel frame[800 * 800];

static Pixel pixel(int x, int y)
{
#ifdef SH3
	return (ROW(y)[x / 2] >> (x & 1 ? 0 : 4)) & 15;
#else
	return ROW(y)[x];
#endif
}

static void labels(void)
{
	Pixel ink = colours[UI_INK], gold = colours[UI_GOLD];
	assert(ink != gold && gold != colours[UI_PAPER]);
	assert(colours[UI_LIGHT] != colours[UI_DARK]);
	assert(colours[UI_LIGHT] != colours[UI_OLIVE]);
	draw_rect(0,0,64,36,UI_PAPER);
	draw_label(1,1,"Aag|",2,UI_INK,UI_GOLD);
	assert(pixel(3,1)==ink && pixel(4,2)==ink);
	assert(pixel(15,1)==gold && pixel(15,5)==ink);
	assert(pixel(27,16)==ink && pixel(35,16)==gold);
	assert(pixel(41,1)==ink && pixel(41,15)==gold);
	assert(pixel(0,1)==colours[UI_PAPER] && pixel(49,1)==colours[UI_PAPER]);
	draw_label(1,17,"?\177",1,UI_LIGHT,UI_DARK);
	for (int y=17; y<25; y++) for (int x=1; x<7; x++)
		assert(pixel(x,y)==pixel(x+6,y));
}

static void preview_bounds(void)
{
	uint8_t thumb[MAP_THUMB_SIZE * MAP_THUMB_SIZE];
	MapThumbBox box;
	memset(thumb,THUMB_SEA,sizeof(thumb));
	map_thumb_bounds(thumb,&box);
	assert(box.left==0 && box.top==0 && box.size==64);
	thumb[26*64+15] = THUMB_WATER;
	thumb[39*64+41] = THUMB_PILL;
	map_thumb_bounds(thumb,&box);
	assert(box.left==13 && box.top==17 && box.size==31);
	draw_thumb(1,1,93,thumb);
	assert(pixel(7,28)==thumbColours[THUMB_WATER]);
	assert(pixel(85,67)==thumbColours[THUMB_PILL]);
	assert(pixel(88,67)==thumbColours[THUMB_SEA]);
	memset(thumb,THUMB_SEA,sizeof(thumb));
	thumb[63*64] = THUMB_BASE;
	map_thumb_bounds(thumb,&box);
	assert(box.left==0 && box.top==59 && box.size==5);
	thumb[63] = THUMB_FOREST;
	map_thumb_bounds(thumb,&box);
	assert(box.left==0 && box.top==0 && box.size==64);
	memset(thumb,THUMB_WATER,sizeof(thumb));
	map_thumb_bounds(thumb,&box);
	assert(box.left==0 && box.top==0 && box.size==64);
}

static void preview(int size)
{
	uint8_t thumb[MAP_THUMB_SIZE * MAP_THUMB_SIZE];
	for (int y=0; y<MAP_THUMB_SIZE; y++) for (int x=0; x<MAP_THUMB_SIZE; x++)
		thumb[y*MAP_THUMB_SIZE+x] = (x+3*y)%THUMB_COLOURS;
	draw_rect(0,0,size+2,size+2,UI_INK);
	draw_thumb(1,1,size,thumb);
	for (int i=0; i<=size+1; i++) {
		assert(pixel(0,i)==colours[UI_INK] && pixel(size+1,i)==colours[UI_INK]);
		assert(pixel(i,0)==colours[UI_INK] && pixel(i,size+1)==colours[UI_INK]);
	}
	for (int y=1; y<=size; y++) for (int x=1; x<=size; x++) {
		int u = (x*MAP_THUMB_SIZE-1)/size, v = (y*MAP_THUMB_SIZE-1)/size;
		assert(pixel(x,y)==thumbColours[thumb[v*MAP_THUMB_SIZE+u]]);
	}
}

static void dump(int w,int h)
{
	int i, j;
	printf("P6\n%d %d\n255\n", w, h);
	for (j = 0; j < h; j++)
		for (i = 0; i < w; i++) {
#ifdef SH3
			int grey = (ROW(j)[i / 2] >> (i & 1 ? 0 : 4)) & 15;
			assert(grey < 4);
			putchar(255 - grey * 85);
			putchar(255 - grey * 85);
			putchar(255 - grey * 85);
#else
			int c = ROW(j)[i];
			putchar((c >> 11) * 255 / 31);
			putchar(((c >> 5) & 63) * 255 / 63);
			putchar((c & 31) * 255 / 31);
#endif
		}
}

#ifdef SH3
static void packed_tiles(void)
{
	for (int id=0; id<(int)(sizeof(terrain8)/sizeof(terrain8[0])); id++) {
		for (int x=-7; x<17; x++) {
			int y = x % 5;
			draw_rect(0,0,18,12,3);
			blit(id,0,x,y,8,17,11);
			for (int j=0; j<12; j++) for (int i=0; i<18; i++) {
				int dx = i-x, dy = j-y;
				int inside = i<17 && j<11 && dx>=0 && dx<8 && dy>=0 && dy<8;
				assert(pixel(i,j) == (inside ? terrain8[id][dy*8+dx] : 2));
			}
		}
	}
}

static void compare_ground(void)
{
	draw_rect(0,0,WIDTH,HEIGHT,1);
	ground(&game);
	memcpy(frame,pixels,STRIDE*HEIGHT);
	draw_rect(0,0,viewWidth,viewHeight,0);
	background(&game);
	assert(!memcmp(frame,pixels,STRIDE*HEIGHT));
}

static void stationary(void)
{
	MapBase *b = game.map.bases;
	mapstore_fill(TERRAIN_GRASS);
	game.map.numBases = 1;
	b->x = 2; b->y = 0; b->active = 0;
	mapstore_set(1,0,TERRAIN_ROAD);
	game.tanks[0].x = game.tanks[0].y = 0;
	for (int w=512; w<=520; w++) {
		centre(&game,0,w,239,0);
		compare_ground();
		compare_ground();
		compare_ground();
		b->active ^= 1;
		compare_ground();
		mapstore_set(255,0,TERRAIN_MINE_GRASS);
		compare_ground();
		mapstore_set_flag(MS_SEEN,255,0,1);
		compare_ground();
		mapstore_set_flag(MS_SEEN,255,0,0);
		mapstore_set(255,0,TERRAIN_FOREST);
		compare_ground();
	}
}
#endif

static void rectangle(int w, int h)
{
	int size = w < h ? w : h;
	int x = (w - size) / 2, y = (h - size) / 2;
	game.tanks[0].x = game.tanks[0].y = 0;
	draw_rect(0,0,WIDTH,HEIGHT,1);
	render_game(w,h,&game,0,0);
	memcpy(frame,pixels,STRIDE * HEIGHT * sizeof(Pixel));
	draw_rect(0,0,w,h,0);
	render_game(w,h,&game,0,0);
	assert(!memcmp(frame,pixels,STRIDE * HEIGHT * sizeof(Pixel)));
	if (w < WIDTH) for (int j=0; j<h; j++) assert(pixel(w,j) == PAPER);
	if (h < HEIGHT) for (int i=0; i<w; i++) assert(pixel(i,h) == PAPER);
	render_overview(w,h,&game,0);
	x += size*3/262; y += size*3/262;
	assert(pixel(x,y) == INK && pixel(x+1+size/256,y) == HERE);
	assert(pixel(w-1,h-1) == INK);
}

static void objectives(void)
{
	MapBase *b = game.map.bases;
	MapPill *p = game.map.pills;
	mapstore_fill(TERRAIN_GRASS);
	game.map.numBases = 1;
	game.map.numPills = 1;
	b->active = p->active = 1;
	b->owner = p->owner = 0;
	b->x = p->x = 128;
	b->y = 64; p->y = 192; p->inTank = 0;
	draw_rect(0,0,WIDTH,HEIGHT,1);
	render_overview(560,200,&game,0);
	assert(pixel(280,51)==PAPER && pixel(281,52)==PAPER);
	assert(pixel(280,149)==MARK && pixel(281,150)==INK);
	assert(pixel(90,80)==PAPER && pixel(470,80)==MARK);
	assert(pixel(560,100)==PAPER && pixel(280,200)==PAPER);
	memcpy(frame,pixels,STRIDE * HEIGHT * sizeof(Pixel));
	b->owner = 1;
	render_overview(560,200,&game,0);
	assert(memcmp(frame,pixels,STRIDE * HEIGHT * sizeof(Pixel)));
	p->inTank = 1;
	memcpy(frame,pixels,STRIDE * HEIGHT * sizeof(Pixel));
	render_overview(560,200,&game,0);
	assert(memcmp(frame,pixels,STRIDE * HEIGHT * sizeof(Pixel)));
	render_overview(160,220,&game,0);
	assert(pixel(30,15)==PAPER && pixel(30,205)==MARK);
	render_overview(160,180,&game,0);
	assert(pixel(30,5)==INK && pixel(30,175)==INK);
}

static void framing(void)
{
	MapInfo *m = &game.map;
	Tank *t = &game.tanks[0];
	MapBox box;
	island_bounds(&box,m,t);
	assert(box.right-box.left < 120 && box.bottom-box.top < 70);
	render_overview(568,214,&game,0);
	assert(pixel(120,107)!=SEA && pixel(440,107)!=SEA);
	assert(pixel(120,4)==SEA && pixel(440,4)==SEA);
#ifndef SH3
	int mh = 640*(box.bottom-box.top+7)/(box.right-box.left+7);
	int gap = (418-mh)/2;
	assert(gap >= 24 && gap < 40);
	render_overview(640,418,&game,0);
	assert(pixel(220,gap/2)==PAPER && pixel(220,418-gap/2)==MARK);
	for (int x=0; x<640; x++) {
		assert(pixel(x,gap-1)==INK && pixel(x,gap)==SEA);
		assert(pixel(x,gap+mh)==INK && pixel(x,gap+mh-1)==SEA);
	}
#endif
	mapstore_fill(TERRAIN_DEEP_SEA);
	m->numStarts = m->numBases = m->numPills = 1;
	m->starts[0].active = m->bases[0].active = m->pills[0].active = 1;
	m->starts[0].x = 1; m->starts[0].y = 20;
	m->bases[0].x = 40; m->bases[0].y = 2;
	m->pills[0].x = 255; m->pills[0].y = 80;
	m->pills[0].inTank = 0;
	t->y = 254*256;
	island_bounds(&box,m,t);
	assert(box.left==1 && box.top==2 && box.right==255 && box.bottom==254);
	mapstore_set(0,255,TERRAIN_GRASS);
	island_bounds(&box,m,t);
	assert(box.left==0 && box.bottom==255);
}

#ifndef SH3
static void scaled_view(int w, int h, int scale)
{
	GameState before;
	Tank *t = game.tanks;
	int size = 16*scale, edge = size/4+2;
	t->x = t->y = 128;
	t->angle = 0;
	t->showSight = 0;
	render_game(w,h,&game,0,scale);
	assert(tile == size && left == size/2-w/2 && top == size/2-h/2);
	for (int j=0; j<size; j++) for (int i=0; i<size; i++) {
		int p = j/scale*16 + i/scale;
		int x = w/2-size/2+i, y = h/2-size/2+j;
		Pixel c = sprites16[AS_TANK_OWN_0][p];
		assert(pixel(x,y) == (c==CLEAR_PIXEL ? terrain16[AT_GRASS][p] : c));
		assert(pixel(x+size,y) == terrain16[AT_FOREST_SINGLE][p]);
	}

	// Aim across each world seam, including turns that just clip the ring.
	t->showSight = 1;
	draw_rect(0,h,w,36,UI_GOLD);
	for (int a=0; a<ANGLE_MAX; a+=ANGLE_MAX/16) {
		uint16_t wx, wy;
		t->angle = a;
		t->x = a < ANGLE_MAX/2 ? 65519 : 17;
		t->y = a < ANGLE_MAX/4 || a >= 3*ANGLE_MAX/4 ? 17 : 65519;
		memcpy(&before,&game,sizeof(game));
		render_game(w,h,&game,0,scale);
		assert(!memcmp(&before,&game,sizeof(game)));
		game_gunsight(&game,0,&wx,&wy);
		int tx = t->x*size/256, ty = t->y*size/256;
		int x = (int16_t)(wx+128-tx*(256/size))/(256/size) + w/2;
		int y = (int16_t)(wy+128-ty*(256/size))/(256/size) + h/2;
		int sx = x + tx - w/2 - left, sy = y + ty - h/2 - top;
		assert(sx >= edge && sx < w-edge && sy >= edge && sy < h-edge);
		assert(sx==x || (sx>x ? sx==edge : sx==w-edge-1));
		assert(sy==y || (sy>y ? sy==edge : sy==h-edge-1));
		for (int d=-1; d<=1; d+=2) {
			assert(pixel(sx+d*edge,sy)==INK && pixel(sx,sy+d*edge)==INK);
			assert(pixel(sx+d*(edge-1),sy)==PAPER && pixel(sx,sy+d*(edge-1))==PAPER);
		}
	}
	for (int x=0; x<w; x++) assert(pixel(x,h)==colours[UI_GOLD]);
}

static void scaling(void)
{
	assert(game_scale_available(400,400));
	assert(!game_scale_available(399,640) && !game_scale_available(640,399));
	memset(&game,0,sizeof(game));
	game.numTanks = game.men[0].inTank = 1;
	game.tanks[0].sightLen = R_GUNSIGHT_MAX;
	mapstore_fill(TERRAIN_GRASS);
	mapstore_set(1,0,TERRAIN_FOREST);
	for (int s=1; s<=2; s++) {
		scaled_view(480,604,s);
		scaled_view(640,444,s);
		scaled_view(640,418,s);
		scaled_view(480,364,s);
		scaled_view(400,382,s);
		scaled_view(512,512,s);
	}
}
#endif

int main(int argc, char **argv)
{
	static uint8_t data[65536];
	GameSetup setup = {0};
	MapSource ms;
	MapMemory mm;
	Tank *k = game.tanks;
	FILE *file = fopen("res/everard.map", "rb");
	int size, step;
	assert(file && render_init() && !mapstore_open(0));
	map_source_memory(&ms, &mm, data, fread(data, 1, sizeof(data), file));
	fclose(file);
	assert(map_parse(&game.map, &ms) == MAP_OK);
	setup.numPlayers = 3;
	setup.hiddenMines = 1;
	setup.allies[0] = 2;
	setup.allies[1] = 1;
	game_init(&game, 42, &setup);
	for (int i = 0; i < 3; i++) {
		k[i].x = 160 * 256 + 128 + i * 512;
		k[i].y = 116 * 256 + 128;
		k[i].angle = 64 * ANGLE_ONE;
		k[i].boat = BOAT_OFF;
	}
	if (argc == 4 || argc == 5) {
		int w=atoi(argv[1]),h=atoi(argv[2]);
		assert(w>0 && w<=WIDTH && h>0 && h<=HEIGHT);
		if (argc == 5) {
			int scale = atoi(argv[4]);
			assert(!strcmp(argv[3],"play") && scale>=0 && scale<=2);
			render_game(w,h,&game,0,scale);
		} else render_overview(w,h,&game,0);
		dump(w,h);
	} else if (argc > 1) {
		size = atoi(argv[1]);
		assert(size >= 128 && size <= HEIGHT);
		if (argc > 2) render_overview(size, size, &game, 0);
		else render_game(size, size, &game, 0, 0);
		dump(size,size);
	} else {
		labels();
		preview_bounds();
		preview(47);
		preview(64);
		preview(137);
		draw_rect(0,0,640,214,0);
		draw_title(2,0,320,222);
		assert(pixel(1,0)==INK && pixel(322,0)==INK);
		assert(pixel(2,0)==titleCells[titleMap[0][0]][0]);
		assert(pixel(321,221)==titleCells[titleMap[55][79]][7]);
		draw_title(0,0,640,111);
		assert(pixel(320,0)==titleCells[titleMap[0][40]][0]);
		draw_rect(0,0,640,222,0);
		draw_rect(201,11,7,1,1);
		assert(pixel(200,11)==INK && pixel(201,11)==PAPER && pixel(207,11)==PAPER && pixel(208,11)==INK);
		draw_text(201,1,"A",1);
		assert(pixel(202,1)==PAPER && pixel(1,0)==INK);
		render_game(192,192,&game,0,0);
		assert(pixel(202,1)==PAPER);
		for (size = 128; size <= HEIGHT; size += 16) {
			render_game(size, size, &game, 0, 0);
			step = size < 256 ? 8 : size < 512 ? 16 : 32;
			assert(tile==step);
			int r = step/4+1;
			Pixel middle = pixel(30,30);
			sight(30,30);
			assert(pixel(30,30) == middle);
			assert(pixel(30+r-1,30) == INK && pixel(30+r,30) == PAPER && pixel(30+r+1,30) == INK);
			sight(0,0);
			sight(size-1,size-1);
			mapstore_set(159, 117, TERRAIN_GRASS);
			render_game(size, size, &game, 0, 0);
			memcpy(frame, pixels, STRIDE * HEIGHT * sizeof(Pixel));
			mapstore_set(159, 117, TERRAIN_MINE_GRASS);
			render_game(size, size, &game, 0, 0);
			assert(!memcmp(frame, pixels, STRIDE * HEIGHT * sizeof(Pixel)));
			game.hiddenMines = 0;
			render_game(size, size, &game, 0, 0);
			assert(memcmp(frame, pixels, STRIDE * HEIGHT * sizeof(Pixel)));
			game.hiddenMines = 1;
			render_overview(size, size, &game, 0);
			memcpy(frame, pixels, STRIDE * HEIGHT * sizeof(Pixel));
			mapstore_set(159, 117, TERRAIN_GRASS);
			render_overview(size, size, &game, 0);
			assert(!memcmp(frame, pixels, STRIDE * HEIGHT * sizeof(Pixel)));
		}
		for (int i=0; i<12; i++) {
			draw_rect(i*40,0,40,40,i%6);
			draw_icon(i*40,0,8 << (i%3),i);
		}
		const int builder[] = {AS_ICON_MANIN, AS_ICON_MANOUT, AS_ICON_MANBACK, AS_ICON_PARA};
		for (int i=0; i<4; i++) for (int n=8; n<=16; n*=2) {
			const Pixel *src = n == 8 ? sprites8[builder[i]] : sprites16[builder[i]];
			draw_rect(0,0,n+2,n,2);
			draw_icon(1,0,n,12+i);
			for (int y=0; y<n; y++) {
				assert(pixel(0,y)==colours[2] && pixel(n+1,y)==colours[2]);
				for (int x=0; x<n; x++) {
					Pixel p = src[y*n+x];
					assert(pixel(x+1,y)==(p==CLEAR_PIXEL ? colours[2] : p));
				}
			}
		}
		framing();
		objectives();
		rectangle(481,199);
		rectangle(523,240);
		rectangle(240,159);
#ifdef SH3
		packed_tiles();
		stationary();
#else
		rectangle(480,641);
		rectangle(800,451);
		rectangle(239,800);
		scaling();
#endif
		puts("CE rendering OK");
	}
	render_close();
	mapstore_close();
	return 0;
}
