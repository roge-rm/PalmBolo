#include <windows.h>
#ifdef WIN32_PLATFORM_PSPC
#include <aygshell.h>
#endif
#include <string.h>
#include "game.h"
#include "mapstore.h"
#include "mapthumb.h"
#include "../resource.h"
#include "network.h"
#include "save.h"
#include "audio.h"
#include "render.h"
#include "mapcatalog.h"
#include "builtin.h"

static const char *const builtinNames[BUILTIN_MAPS] = BUILTIN_NAMES;
static uint8_t custom[65535];
static WCHAR path[MAX_PATH];
static int folder;
static char mapName[28];
static int mapIndex;
static const uint8_t *preview;
static GameState game;
static GameInput input[GAME_MAX_TANKS];
static GameSetup setup;
static int teams, resumed, soundOn = 1;
static HWND window;
static DWORD lastTick, lastDraw;
static int width, height, scale, fieldW, fieldH, wide;
static int gameScale;
static int closePending, online, overview, keyBits, active;
static int focus, autoFire, hadStart;
static uint8_t pressed[256];
#ifdef WIN32_PLATFORM_PSPC
static int centreHeld;
static DWORD centreAt;
#define HOLD_MS 500
#endif
static int heldKeys[2];
#ifndef WIN32_PLATFORM_PSPC
static int previousKeys;
#endif
static DWORD hintAt;
static const char *hint;
static char ip[16];
static const char *notice = "";
enum { MENU, NEW_MATCH, SETTINGS, ADDRESS, LOBBY, PLAY, LEAVE, RESULTS, ERROR_PAGE, COMMANDS };
static int page, settingsFrom, networkMatch;
enum { NEW_GAME=256, SOLO, HOST, JOIN, OPTIONS, QUIT, BACK, MAP, BOTS, LEVEL, TYPE,
	TIME, TEAMS, MINES, CONNECT, START, EXIT_GAME, END_GAME, VIEW, RESUME_GAME,
	SOUND_OPTION, SCALE_OPTION, DISCARD, AUTO_FIRE, TOOL };
typedef struct Button { int x,y,w,h,command; } Button;
static Button buttons[24];
static int count;

static void FitWindow(HWND w)
{
#ifdef WIN32_PLATFORM_PSPC
	SHFullScreen(w, SHFS_HIDETASKBAR | SHFS_HIDESIPBUTTON | SHFS_HIDESTARTICON);
#elif defined(ARM) || defined(SH3)
	RECT area;
	if (SystemParametersInfo(SPI_GETWORKAREA, 0, &area, 0) &&
	    area.right - area.left >= 320 && area.bottom - area.top >= 208) {
		MoveWindow(w, area.left, area.top, area.right - area.left, area.bottom - area.top, TRUE);
		return;
	}
#ifdef SH3
	// The 360LX taskbar takes the bottom 26 pixels.
	MoveWindow(w, 0, 0, 640, 214, TRUE);
	return;
#endif
#endif
	MoveWindow(w, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), TRUE);
}

static void ClearInput(void)
{
#ifdef WIN32_PLATFORM_PSPC
	centreHeld = 0;
#endif
	autoFire = 0;
	keyBits = heldKeys[0] = heldKeys[1] = 0;
#ifndef WIN32_PLATFORM_PSPC
	previousKeys = 0;
#endif
	hint = NULL;
	memset(input, 0, sizeof(input));
}

static void Show(int next)
{
	GameInput queued = input[0];
	int commands = next == COMMANDS || (page == COMMANDS && next == PLAY);
	ClearInput();
	if (commands) input[0] = queued;
	hadStart = 0;
	if (page == PLAY && next != PLAY) AudioStop();
	if (next == PLAY) networkMatch = online;
	if (next == SETTINGS) settingsFrom = page;
	page = next;
	focus = next == MENU ? NEW_GAME : next == NEW_MATCH ? SOLO :
		next == COMMANDS || next == LEAVE ? BACK : 0;
	count = 0;
	lastTick = GetTickCount();
	InvalidateRect(window, NULL, FALSE);
}

static void SetPath(const WCHAR *name)
{
	int i = folder;
	while (*name && i < MAX_PATH-1) path[i++] = *name++;
	path[i] = 0;
}

// Start with the same bytes that produced the preview.
static const uint8_t *mapData;
static DWORD mapLength;

static void PreviewMap(void)
{
	static uint8_t pixels[MAP_THUMB_SIZE * MAP_THUMB_SIZE];
	MapMemory memory;
	MapSource source;
	DWORD read;
	HANDLE file;
	int ok;
	preview = NULL;
	notice = "";
	if (mapIndex < BUILTIN_MAPS) {
		strcpy(mapName, builtinNames[mapIndex]);
		mapData = builtinData[mapIndex];
		mapLength = builtinSize[mapIndex];
	} else {
		file = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
		if (file == INVALID_HANDLE_VALUE) { notice = "Cannot open map"; return; }
		mapLength = GetFileSize(file, NULL);
		ok = mapLength && mapLength <= sizeof(custom) &&
			ReadFile(file, custom, mapLength, &read, NULL) && read == mapLength;
		CloseHandle(file);
		if (!ok) { notice = "Cannot read map"; return; }
		mapData = custom;
	}
	map_source_memory(&source, &memory, mapData, mapLength);
	if (map_thumb(&source, pixels) != MAP_OK) { notice = "Invalid map"; return; }
	memory.pos = 0;
	if (map_thumb_detail(&source, pixels) != MAP_OK) { notice = "Invalid map"; return; }
	// The last byte of the BMAPBOLO header counts tank starts.
	if (!mapData[11]) { notice = "Map has no start"; return; }
	preview = pixels;
}

static void NextMap(int step)
{
	WIN32_FIND_DATA data;
	HANDLE find;
	int wanted = mapIndex + step, n = BUILTIN_MAPS - 1, i;
	if (wanted >= 0 && wanted < BUILTIN_MAPS) {
		mapIndex = wanted;
		PreviewMap();
		return;
	}
	// Going backwards from the first map selects the last available file.
	mapIndex = wanted < 0 ? BUILTIN_MAPS - 1 : 0;
	SetPath(L"*.map");
	find = FindFirstFile(path, &data);
	if (find != INVALID_HANDLE_VALUE) {
		do {
			if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
			for (i = 0; data.cFileName[i]; i++) {}
			if (folder+i >= MAX_PATH) continue;
			n++;
			if (wanted >= 0 && n != wanted) continue;
			SetPath(data.cFileName);
			for (i = 0; i < (int)sizeof(mapName)-1 && data.cFileName[i]; i++)
				mapName[i] = data.cFileName[i] < 128 ? (char)data.cFileName[i] : '?';
			mapName[i] = 0;
			mapIndex = n;
			if (wanted >= 0) break;
		} while (FindNextFile(find, &data));
		FindClose(find);
	}
	PreviewMap();
}

static void Begin(int command)
{
	MapMemory memory;
	MapSource source;
	int i, j, n = 1 + setup.numBots, half = (n+1)/2;
	notice = "";
	if (command != CONNECT && !preview) {
		PreviewMap();
		if (!preview) return;
	}
	overview = 0;
	if (command == SOLO) {
		mapstore_open(TERRAIN_DEEP_SEA);
		map_source_memory(&source, &memory, mapData, mapLength);
		if (map_parse(&game.map, &source) != MAP_OK || !game.map.numStarts) {
			notice = "Invalid map"; return;
		}
		resumed = 0;
		memset(setup.allies, 0, sizeof(setup.allies));
		if (teams)
			for (i=0;i<n;i++)
				for (j=0;j<n;j++)
					if (i != j && (i < half) == (j < half)) setup.allies[i] |= 1 << j;
		game_set_viewer(0);
		game_init(&game, GetTickCount(), &setup);
		Show(PLAY);
	} else {
		online = command == HOST ? NetHost(&game, mapData, (uint16_t)mapLength, &setup, teams, mapName) : NetJoin(&game, ip);
		if (!online) { notice = NetStatus(); Show(ERROR_PAGE); }
		else Show(LOBBY);
	}
}

static char *Number(char *s, unsigned n)
{
	char *end = s + strlen(s);
	if (n >= 10) { Number(s, n / 10); end = s + strlen(s); }
	*end++ = '0' + n % 10;
	*end = 0;
	return s;
}

// Fit names and messages to their cell. Long player names can exceed
// the first column of the results table even at the smallest size.
enum { ALIGN_LEFT, ALIGN_CENTRE, ALIGN_RIGHT };
static void Caption(int x, int y, int w, int h, const char *label, int size, int align, int ink, int paper)
{
	int n = (int)strlen(label);
	char shortName[32];
	if (!n || w < 6) return;
	while (size > 1 && (6*n*size > w || 8*size > h)) size--;
	if (6*n > w) {
		n = min(w/6,(int)sizeof(shortName)-1);
		memcpy(shortName,label,n);
		shortName[n-1] = '.';
		shortName[n] = 0;
		label = shortName;
	}
	if (align == ALIGN_CENTRE) x += (w-6*n*size)/2;
	if (align == ALIGN_RIGHT) x += w-6*n*size;
	draw_label(x,y+(h-8*size)/2,label,size,ink,paper);
}

static void Heading(int x, int y, int w, const char *title)
{
	int s = scale;
	draw_rect(x,y,w,24*s,UI_DARK);
	draw_rect(x,y+24*s,w,2*s,UI_GOLD);
	Caption(x+8*s,y,w-16*s,24*s,title,2*s,ALIGN_LEFT,UI_LIGHT,UI_DARK);
}

static int HitBox(int x, int y, int w, int h, int command)
{
	Button *b = &buttons[count++];
	b->x=x; b->y=y; b->w=w; b->h=h; b->command=command;
	if (!focus) focus = command;
	return command == focus;
}

static int ButtonFrame(int x, int y, int w, int h, int command)
{
	int s = scale;
	int paper = HitBox(x,y,w,h,command) ? UI_GOLD : UI_PAPER;
	draw_rect(x+2*s,y+2*s,w-4*s,h-4*s,UI_INK);
	draw_rect(x+3*s,y+3*s,w-6*s,h-6*s,paper);
	return paper;
}

static void ButtonAt(int x, int y, int w, int h, const char *label, int command)
{
	int paper = ButtonFrame(x,y,w,h,command);
	Caption(x+4*scale,y,w-8*scale,h,label,2*scale,ALIGN_CENTRE,UI_INK,paper);
}

static void TitleMenu(void)
{
	static const char *labels[] = {"Resume","New game","Join game","Settings","Quit"};
	static const int actions[] = {RESUME_GAME,NEW_GAME,JOIN,OPTIONS,QUIT};
	int s = scale, left = 0, top = 0, saved = SaveExists();
	int cols = height < 280*s && width < 2*height ? 2 : 1;
	int rows = 4/cols+saved;
	int w, x, y, h, i, bottom = height-14*s;
	draw_rect(0,0,width,height,UI_DARK);
	if (width >= 2*height) {
		left = min(height*320/222,width-160*s);
		draw_title(0,(height-left*222/320)/2,left,left*222/320);
		draw_rect(left,0,2*s,height,UI_GOLD);
	} else {
		top = min(width*222/320,bottom-((cols == 2 ? 28 : 24)*rows+6)*s);
		draw_title(0,0,width,top);
		draw_rect(0,top,width,2*s,UI_GOLD);
	}
	w = cols == 2 ? min(width/2-2*s,174*s) : min((width-left)*3/4,244*s);
	x = (width+left-w*cols)/2;
	h = min((bottom-top-4*s)/rows,36*s);
	y = top+(bottom-top-rows*h)/2+s;
	for (i=0;i<4+saved;i++) {
		int px = cols == 2 && i == 4 ? x+w/2 : x+i%cols*w;
		ButtonAt(px,y+i/cols*h,w,h,labels[i+1-saved],actions[i+1-saved]);
	}
	Caption(left+5*s,bottom,width-left-50*s,12*s,notice,s,ALIGN_LEFT,UI_LIGHT,UI_DARK);
	Caption(left,bottom,width-left-4*s,12*s,kAppVersion,s,ALIGN_RIGHT,UI_LIGHT,UI_DARK);
}

static void Footer(int x, int w, int slot, int slots, const char *label, int command)
{
	int bw = min(w/slots,144*scale);
	ButtonAt(x+(w-bw*slots)/2+slot*bw,height-31*scale,bw,30*scale,label,command);
}

static void Selector(int x, int y, int w, int h, const char *label, int command)
{
	int paper = ButtonFrame(x,y,w,h,command), s = scale;
	Caption(x+5*s,y,12*s,h,"<",2*s,ALIGN_LEFT,UI_INK,paper);
	Caption(x+17*s,y,w-34*s,h,label,2*s,ALIGN_CENTRE,UI_INK,paper);
	Caption(x+w-17*s,y,12*s,h,">",2*s,ALIGN_LEFT,UI_INK,paper);
}

static void NewMatch(int x, int y, int w, int h)
{
	int s = scale, side = preview && w >= 300*s && width*4 >= height*5;
	int strip = side && w < h+220*s;
	int row = min(34*s,h/5);
	int size, px, py;
	char bots[12] = "Bots ";
	if (strip) {
		Selector(x,y+2*s,w,row,mapName,MAP);
		y += row+2*s;
		h -= row+2*s;
	}
	size = side ? min(h-12*s,w-128*s) : min(w-12*s,h-2*row-12*s);
	size = min(size,200*s);
	px = side ? x : (width-size)/2;
	py = y+(h-size-(side ? 0 : 2*row))/2;
	if (preview) {
		draw_rect(px-s,py-s,size+2*s,size+2*s,UI_INK);
		draw_thumb(px,py,size,preview);
	} else Caption(x,py,w,size,notice,2*s,ALIGN_CENTRE,UI_INK,UI_PAPER);
	if (side) {
		x += size+10*s;
		w -= size+10*s;
		y += (h-(strip ? 2 : 3)*row)/2;
		if (!strip) {
			Selector(x,y,w,row,mapName,MAP);
			y += row;
		}
		Selector(x,y,w,row,Number(bots,setup.numBots),BOTS);
		ButtonAt(x,y+row,w,row,"Settings",OPTIONS);
	} else {
		y = py+size+4*s;
		Selector(x,y,w,row,mapName,MAP);
		Selector(x,y+row,w/2,row,Number(bots,setup.numBots),BOTS);
		ButtonAt(x+w/2,y+row,w-w/2,row,"Settings",OPTIONS);
	}
}

static int GameScale(void)
{
	if (!game_scale_available(width,height)) return 0;
	return gameScale ? gameScale : game_default_scale(fieldW,fieldH);
}

static void Settings(int x, int y, int w, int h)
{
	static const char *levels[] = {"","Easy","Normal","Hard"};
	static const char *types[] = {"Open","Tournament","Strict"};
	static const char *labels[] = {"Bot level","Game","Time limit","Teams","Mines","Sound","Game scale"};
	static const int actions[] = {LEVEL,TYPE,TIME,TEAMS,MINES,SOUND_OPTION,SCALE_OPTION};
	char duration[16] = "";
	const char *values[7];
	int zoom = GameScale(), rows = zoom ? 7 : 6;
	int i, s = scale, row = min(40*s,(h-4*s)/rows);
	values[0] = levels[setup.botLevel];
	values[1] = types[setup.gameType];
	values[2] = setup.timeLimit ? strcat(Number(duration,setup.timeLimit)," min") : "Off";
	values[3] = teams ? "Two" : "Off";
	values[4] = setup.hiddenMines ? "Hidden" : "Visible";
	values[5] = soundOn ? "On" : "Off";
	values[6] = zoom == 2 ? "2x" : "1x";
	y += (h-rows*row)/2;
	for (i=0;i<rows;i++,y+=row) {
		int selected = HitBox(x,y,w,row,actions[i]);
		int paper = selected ? UI_GOLD : i%2 ? UI_PAPER : UI_LIGHT;
		int n = (int)strlen(labels[i])*12*s;
		draw_rect(x,y,w,row,paper);
		Caption(x+5*s,y,n,row,labels[i],2*s,ALIGN_LEFT,UI_INK,paper);
		Caption(x+n+9*s,y,w-n-29*s,row,values[i],2*s,ALIGN_RIGHT,UI_INK,paper);
		Caption(x+w-15*s,y,12*s,row,">",2*s,ALIGN_RIGHT,UI_INK,paper);
	}
}

static void Address(int y, int h)
{
	int i, s = scale, row = min((h-22*s)/5,42*s);
	int w = min(width-12*s,286*s), x = (width-w)/2;
	char digit[2] = "0";
	y += (h-5*row-20*s)/2;
	Caption(x+2*s,y,w-4*s,20*s,"Host IPv4",2*s,ALIGN_LEFT,UI_INK,UI_PAPER);
	y += 20*s;
	draw_rect(x+2*s,y+2*s,w-4*s,row-4*s,UI_INK);
	draw_rect(x+3*s,y+3*s,w-6*s,row-6*s,UI_LIGHT);
	Caption(x+8*s,y,w-16*s,row,ip,2*s,ALIGN_LEFT,UI_INK,UI_LIGHT);
	draw_rect(x+8*s+12*s*(int)strlen(ip),y+(row-14*s)/2,s,14*s,UI_INK);
	for (i=0;i<12;i++) {
		digit[0] = "123456789.0<"[i];
		ButtonAt(x+i%3*(w/3),y+(1+i/3)*row,w/3,row,digit[0]=='<' ? "Del" : digit,digit[0]);
	}
}

static void Alert(const char *text)
{
	hint = text;
	hintAt = GetTickCount();
}

static void Order(int action, uint8_t x, uint8_t y)
{
	uint8_t terrain = game_terrain(x,y);
	input[0].build = action;
	input[0].buildX = x;
	input[0].buildY = y;
	Alert(action == BUILD_TREE ? "Gather wood" : action == BUILD_WALL ? "Wall - 2 wood" :
		action == BUILD_ROAD ? "Road - 2 wood" : action == BUILD_PILL ? "Build pillbox" : "Plant mine");
	if (action == BUILD_WALL || action == BUILD_ROAD) {
		if (terrain == TERRAIN_FOREST || terrain == TERRAIN_MINE_FOREST)
			Alert("Trees - gather wood");
		else if (terrain == TERRAIN_RIVER)
			Alert(action == BUILD_WALL ? "Boat - 20 wood" : "Bridge - 2 wood");
	}
}

static const char *Status(const Tank *t)
{
	const char *status = online ? NetStatus() : "";
	if (*status) return status;
	if (hint && GetTickCount()-hintAt < 1600) return hint;
	hint = NULL;
	if (!t->shells && !t->destroyed) return "No shells";
	return "";
}

// The ownership marks use the same 3 by 3 shapes as the Palm panel.
static void Marks(int x, int y, int w, int base)
{
	static const int shapes[] = {0x010,0x1FF,0x1EF,0x145};
	static const int shades[] = {3,5,6,4};
	const MapInfo *m = &game.map;
	int i, n = base ? m->numBases : m->numPills;
	int slots = base ? MAP_MAX_BASES : MAP_MAX_PILLS;
	int s = w >= 7*slots*scale ? 2*scale : scale;
	for (i=0;i<n;i++) {
		int j, owner, dead, kind, shape;
		int left = x + (2*i+1)*w/(2*slots) - 3*s/2;
		if (base) {
			const MapBase *b = m->bases+i;
			if (!b->active) continue;
			owner = b->owner;
			dead = b->armour <= R_BASE_CAPTURE_ARMOUR;
		} else {
			const MapPill *p = m->pills+i;
			if (!p->active) continue;
			owner = p->owner;
			dead = !p->armour;
		}
		kind = game_owner_kind(&game,(uint8_t)owner,game_viewer());
		shape = dead ? 0x038 : shapes[kind];
		if (!base && m->pills[i].inTank) shape = 0x0BA;
		if (shape == 0x010)
			draw_rect(left+s/2,y-s,2*s,2*s,shades[kind]);
		else for (j=0;j<9;j++)
			if (shape & (1<<j)) draw_rect(left+(j%3)*s,y-3*s/2+(j/3)*s,s,s,shades[kind]);
	}
}

static void Supplies(int y, int w, Tank *t, Builder *b)
{
	static const int colours[] = {5,7,4,5};
	int i, s = scale, values[4];
	int man = b->isDead ? 3 : b->inTank ? 0 : b->state == LGM_STATE_GOING ? 1 : 2;
	char buf[16];
	values[0] = t->armour; values[1] = t->shells;
	values[2] = t->mines; values[3] = t->trees;
	for (i=0;i<4;i++) {
		int x = i*w/4 + 2*s, end = (i+1)*w/4;
		int bar = x+9*s, bw = end-14*s-bar;
		int fill = ((bw-2)*values[i]+39)/40;
		draw_icon(x,y,8*s,i);
		draw_rect(bar,y+s,bw,6*s,values[i] ? 0 : 4);
		draw_rect(bar+1,y+s+1,bw-2,6*s-2,1);
		if (fill) draw_rect(bar+1,y+s+1,fill,6*s-2,values[i]<10 ? 4 : colours[i]);
		if (i == 3) {
			int at = bar+1+(bw-2)*R_LGM_COST_BOAT/R_TANK_FULL_TREES;
			draw_rect(at,y,s,2*s,0);
			draw_rect(at,y+6*s,s,2*s,0);
		}
		draw_label(end-13*s,y,Number(strcpy(buf,""),values[i]),s,0,2);
	}
	draw_icon(w+2*s,y,8*s,12+man);
	if (t->numCarry) {
		draw_icon(w+12*s,y,8*s,4);
		draw_label(w+21*s,y,Number(strcpy(buf,""),t->numCarry),s,0,2);
	}
}

static void Panel(void)
{
	int vt = game_viewer_tank(&game), s = scale;
	Tank *t = &game.tanks[vt];
	const char *status = Status(t);
	int y = fieldH+2*s;
	int w = wide ? width*2/5 : width-68*s;
	int x = wide ? w+36*s : 2*s;
	int end = wide ? width-34*s : width-2*s;
	unsigned left = game.tick < game.timeLimit ? (game.timeLimit-game.tick+49)/50 : 0;
	char buf[16] = "";
	draw_rect(0,fieldH,width,s,0);
	draw_rect(0,fieldH+s,width,height-fieldH-s,2);
	Supplies(y,w,t,&game.men[vt]);
	if (game.timeLimit) {
		Number(buf,left/60);
		Number(strcat(buf,left%60 < 10 ? ":0" : ":"),left%60);
	} else strcpy(buf,"--:--");
	draw_label(width-32*s,y,buf,s,0,2);
	if (!wide) y += 8*s;
	draw_label(x,y,Number(strcpy(buf,"Range "),t->sightLen),s,0,2);
	x += 52*s;
	if (autoFire) {
		draw_label(x,y,"Auto fire",s,0,2);
		x += 56*s;
	}
	if (*status)
		draw_label(end-6*s*(int)strlen(status),y,status,s,0,2);
	else {
		Marks(x,y+4*s,(end-x)/2,0);
		Marks(x+(end-x)/2,y+4*s,(end-x)/2,1);
	}
}

static void Commands(int x, int y, int w, int row)
{
	static const int commands[] = {
		BACK,VIEW,IN_MINE,AUTO_FIRE,IN_SIGHT_NEAR,IN_SIGHT_FAR,
		TOOL+1,TOOL+2,TOOL+3,TOOL+4,TOOL+5,EXIT_GAME
	};
	static const char *compact[] = {
		"Continue","Map","Drop","Auto fire","Nearer","Further",
		"Trees","Road","Wall","Pillbox","Plant","Leave"
	};
	static const char *labels[] = {
		"Continue","Map","Drop mine","Auto fire","Nearer","Further",
		"Trees","Road","Wall","Pillbox","Plant mine","Leave"
	};
#ifndef WIN32_PLATFORM_PSPC
	static const char *keys[] = {
		"Continue","V Map","Z Drop mine","Auto fire","K Nearer","L Further",
		"T Trees","R Road","W Wall","G Pillbox","M Plant mine","Esc Leave"
	};
#endif
	static const int icons[] = {-1,-1,2,1,10,11,5,6,7,8,9,-1};
	int i, s = scale, cell = w/2, icon = 16*s;
	const char **names = cell >= 151*s ? labels : compact;
#ifndef WIN32_PLATFORM_PSPC
	if (cell >= 175*s) names = keys;
#endif
	for (i=0;i<12;i++) {
		int px = x+i%2*cell, py = y+i/2*row;
		int paper = ButtonFrame(px,py,cell,row,commands[i]);
		int pad = 3*s;
		if (icons[i] >= 0 && !(names == compact && commands[i] == AUTO_FIRE)) {
			draw_icon(px+5*s,py+(row-icon)/2,icon,icons[i]);
			pad = icon+8*s;
		}
		Caption(px+pad,py,cell-pad-3*s,row,names[i],2*s,ALIGN_CENTRE,UI_INK,paper);
	}
}

static void Dialog(void)
{
	int s = scale, rows = page == COMMANDS ? 6 : online ? 2 : 3;
	int row = min((fieldH-36*s)/rows,36*s);
	int w = min(width-2*s,(page == COMMANDS ? 440 : 312)*s);
	int h = row*rows+(page == LEAVE && *notice ? 54 : 32)*s;
	int x = (width-w)/2, y = (fieldH-h)/2;
	draw_rect(x-s,y-s,w+2*s,h+2*s,UI_INK);
	draw_rect(x,y,w,h,UI_DARK);
	Heading(x,y,w,page == COMMANDS ? "Commands" : "Leave game?");
	y += 28*s;
	x += s;
	w -= 2*s;
	if (page == COMMANDS) Commands(x,y,w,row);
	else {
		ButtonAt(x,y,w,row,"Continue",BACK);
		if (online) ButtonAt(x,y+row,w,row,"Leave",END_GAME);
		else {
			ButtonAt(x,y+row,w,row,!resumed && SaveExists() ? "Replace save" : "Save and leave",END_GAME);
			ButtonAt(x,y+2*row,w,row,"Discard game",DISCARD);
			Caption(x,y+3*row,w,22*s,notice,2*s,ALIGN_CENTRE,UI_LIGHT,UI_DARK);
		}
	}
}

static int Stripe(int x, int y, int w, int h, int row, int local)
{
	int paper = row == local ? UI_GOLD : row%2 ? UI_PAPER : UI_LIGHT;
	draw_rect(x,y,w,h,paper);
	return paper;
}

static const char *PlayerName(int i, char *buf, int w)
{
	const char *name = NetName(i);
	int j, players = NetPlayers();
	if (i >= players) return Number(strcpy(buf,"Bot "),i-players+1);
	if (!*name) return Number(strcpy(buf,"Player "),i+1);
	for (j=0;j<players;j++) {
		if (i != j && !strcmp(name,NetName(j))) {
			// Keep the slot number visible even in the narrow results column.
			int n = min((int)strlen(name),w/6-2);
			memcpy(buf,name,n);
			buf[n] = ' ';
			buf[n+1] = 0;
			return Number(buf,i+1);
		}
	}
	return name;
}

static void Lobby(int x, int y, int w, int h)
{
	int i, s = scale, ready = NetCanStart(), n = NetPlayers()+NetBots();
	int row = min((h-6*s)/(n+3),26*s);
	int size = min(row/8,2*s), names = size;
	char buf[24];
	for (i=0;i<n;i++) {
		int len = (int)strlen(PlayerName(i,buf,w-8*s));
		int info = NetMapPercent(i) >= 0 ? 9 : NetTeams() ? 7 : 0;
		names = min(names,(w-8*s)/(6*(len+info)));
	}
	Caption(0,0,width-8*s,24*s,"UDP 5046",2*s,ALIGN_RIGHT,UI_LIGHT,UI_DARK);
	Caption(x,y,w,row,NetMapName(),size,ALIGN_LEFT,UI_INK,UI_PAPER);
	y += row+2*s;
	draw_rect(x,y,w,row,UI_OLIVE);
	Caption(x+4*s,y,w-8*s,row,"Players",size,ALIGN_LEFT,UI_LIGHT,UI_OLIVE);
	for (i=0;i<n;i++) {
		int pct = NetMapPercent(i), paper;
		y += row;
		paper = Stripe(x,y,w,row,i,NetSlot());
		Caption(x+4*s,y,w-8*s,row,PlayerName(i,buf,w-8*s),names,ALIGN_LEFT,UI_INK,paper);
		if (pct >= 0 || NetTeams()) {
			if (pct >= 0) strcat(Number(strcpy(buf,"Map "),pct),"%");
			else strcpy(buf,i < (n+1)/2 ? "Team 1" : "Team 2");
			Caption(x,y,w-4*s,row,buf,names,ALIGN_RIGHT,UI_INK,paper);
		}
	}
	y = height-34*s-row;
	draw_rect(x,y,w,row,UI_LIGHT);
	Caption(x+4*s,y,w-8*s,row,NetStatus(),size,ALIGN_LEFT,UI_INK,UI_LIGHT);
	if (ready != hadStart) focus = ready ? START : END_GAME;
	hadStart = ready;
	if (ready) Footer(x,w,0,2,"Start",START);
	Footer(x,w,ready,ready+1,"Cancel",END_GAME);
}

static void Results(int x, int y, int w, int h)
{
	static const char *headers[] = {"Player","Kills","Died","Base","Pill"};
	int s = scale, row = min((h-8*s)/(1+game.numTanks),30*s);
	int i, j, size = min(row/8,2*s), head = min(size,(w-8*s)/150);
	int cw = w*15/100, extra = 6*head, names, local = game_viewer_tank(&game);
	char buf[24];
	if (cw < 27*head) cw = 27*head;
	names = w-4*cw-extra;
	y += 4*s;
	draw_rect(x,y,w,row,UI_OLIVE);
	Caption(x+4*s,y,names-8*s,row,headers[0],head,ALIGN_LEFT,UI_LIGHT,UI_OLIVE);
	for (j=0;j<4;j++) {
		int px = x+names+j*cw+(j ? extra : 0);
		Caption(px,y,j ? cw : cw+extra,row,headers[j+1],head,ALIGN_CENTRE,UI_LIGHT,UI_OLIVE);
	}
	for (i=0;i<game.numTanks;i++) {
		const Tank *t = game.tanks+i;
		const char *name = networkMatch ? PlayerName(i,buf,names-8*s) :
			i == local ? "Player" : Number(strcpy(buf,"Bot "),i);
		int paper, stat[4];
		y += row;
		paper = Stripe(x,y,w,row,i,local);
		Caption(x+4*s,y,names-8*s,row,name,size,ALIGN_LEFT,UI_INK,paper);
		stat[0] = t->kills;
		stat[1] = t->deaths;
		stat[2] = stat[3] = 0;
		for (j=0;j<game.map.numBases;j++)
			stat[2] += game.map.bases[j].active && game.map.bases[j].owner == t->player;
		for (j=0;j<game.map.numPills;j++)
			stat[3] += game.map.pills[j].active && game.map.pills[j].owner == t->player;
		for (j=0;j<4;j++) {
			int px = x+names+j*cw+(j ? extra : 0);
			Caption(px,y,j ? cw : cw+extra,row,Number(strcpy(buf,""),stat[j]),size,ALIGN_CENTRE,UI_INK,paper);
		}
	}
	if (online)
		Caption(x,height-32*s,w,32*s,"Waiting for players",2*s,ALIGN_CENTRE,UI_LIGHT,UI_DARK);
	else Footer(x,w,0,1,"OK",END_GAME);
}

static void Paint(void)
{
	static const char *titles[] = {"","New game","Settings","Join game","Join game","","","Time is up","Network"};
	int s = scale, w = min(width-12*s,480*s), x = (width-w)/2;
	int y = 26*s, h = height-58*s;
	count = 0;
	if (page == PLAY || page == COMMANDS || page == LEAVE) {
		if (page == PLAY && overview) render_overview(fieldW,fieldH,&game,game_viewer());
		else render_game(fieldW,fieldH,&game,game_viewer(),GameScale());
		Panel();
		if (page != PLAY) Dialog();
		return;
	}
	if (page == MENU) { TitleMenu(); return; }
	Heading(0,0,width,page == LOBBY && NetIsHost() ? "Host game" : titles[page]);
	draw_rect(0,y,width,h,UI_PAPER);
	draw_rect(0,y+h,width,s,UI_EDGE);
	draw_rect(0,y+h+s,width,31*s,UI_DARK);
	switch (page) {
	case NEW_MATCH:
		NewMatch(x,y,w,h);
		Footer(x,w,0,3,"Start",SOLO);
		Footer(x,w,1,3,"Host",HOST);
		Footer(x,w,2,3,"Back",BACK);
		break;
	case SETTINGS:
		Settings(x,y,w,h);
		Footer(x,w,0,1,"Back",BACK);
		break;
	case ADDRESS:
		Address(y,h);
		Footer(x,w,0,2,"Join",CONNECT);
		Footer(x,w,1,2,"Back",BACK);
		break;
	case LOBBY: Lobby(x,y,w,h); break;
	case ERROR_PAGE:
		Caption(x,y,w,h,notice,2*s,ALIGN_CENTRE,UI_INK,UI_PAPER);
		Footer(x,w,0,1,"Back",END_GAME);
		break;
	case RESULTS: Results(x,y,w,h); break;
	}
}

static void Build(int action)
{
	uint16_t wx, wy;
	game_gunsight(&game,game_viewer_tank(&game),&wx,&wy);
	Order(action,(uint8_t)((wx+128)>>8),(uint8_t)((wy+128)>>8));
}

static int Adjustable(int command)
{
	return (command >= MAP && command <= MINES) || command == SOUND_OPTION || command == SCALE_OPTION;
}

static void Adjust(int command, int step)
{
	switch (command) {
	case MAP: NextMap(step); break;
	case BOTS: setup.numBots = (setup.numBots+GAME_MAX_TANKS+step)%GAME_MAX_TANKS; break;
	case LEVEL: setup.botLevel = (setup.botLevel-1+BOT_HARD+step)%BOT_HARD+1; break;
	case TYPE: setup.gameType = (setup.gameType+3+step)%3; break;
	case TIME: setup.timeLimit = (setup.timeLimit+35+5*step)%35; break;
	case TEAMS: teams ^= 1; break;
	case MINES: setup.hiddenMines ^= 1; break;
	case SOUND_OPTION: soundOn ^= 1; break;
	case SCALE_OPTION:
		gameScale = GameScale() == 2 ? 1 : 2;
		SaveGameScale(gameScale);
		break;
	}
	InvalidateRect(window,NULL,FALSE);
}

static void Action(int command)
{
	int n = strlen(ip);
	if (Adjustable(command)) { Adjust(command,1); return; }
	notice = "";
	if (page == COMMANDS) {
		Show(PLAY);
		if (command == BACK) return;
	}
	switch (command) {
	case NEW_GAME: PreviewMap(); Show(NEW_MATCH); break;
	case SOLO: case HOST: case CONNECT: Begin(command); break;
	case RESUME_GAME:
		if (ResumeSolo(&game)) {
			overview = 0;
			resumed = 1;
			Show(PLAY);
		} else notice = "Cannot read save";
		break;
	case OPTIONS: Show(SETTINGS); break;
	case JOIN: Show(ADDRESS); break;
	case QUIT: PostQuitMessage(0); break;
	case BACK:
		if (page == SETTINGS && settingsFrom == NEW_MATCH) {
			if (!preview) PreviewMap();
			Show(NEW_MATCH);
		} else Show(page == LEAVE ? PLAY : MENU);
		break;
	case START: NetStart(); break;
	case EXIT_GAME: Show(LEAVE); break;
	case DISCARD: Show(MENU); break;
	case END_GAME:
		if (page == RESULTS && online) break;
		if (page == LEAVE && !online && !SaveSolo(&game)) {
			notice = "Could not save game";
			break;
		}
		if (online) NetEnd();
		online = 0;
		Show(MENU);
		break;
	case VIEW: overview ^= 1; break;
	case AUTO_FIRE: autoFire = 1; break;
	default:
		if (page == ADDRESS) {
			if (command == '<' && n) ip[n-1] = 0;
			else if (n < 15 && ((command >= '0' && command <= '9') || command == '.')) {
				ip[n] = command;
				ip[n+1] = 0;
			}
		} else if (command > TOOL) Build(command-TOOL);
		else input[0].keys |= command;
	}
	InvalidateRect(window, NULL, FALSE);
}

static void Tap(int x, int y)
{
	int i;
	for (i=0;i<count;i++) {
		Button *b = buttons+i;
		if (x >= b->x && x < b->x+b->w && y >= b->y && y < b->y+b->h) {
			focus = b->command;
			if ((focus == MAP || focus == BOTS) && x < b->x+24*scale)
				Adjust(focus,-1);
			else Action(focus);
			return;
		}
	}
}

static void Navigate(int code)
{
	int i, step = code == VK_UP || code == VK_LEFT ? -1 : 1;
	if (!count) {
		if ((code == VK_RETURN || code == VK_SPACE) && (focus == NEW_GAME || focus == SOLO))
			Action(focus);
		return;
	}
	for (i=0;i<count;i++) if (buttons[i].command == focus) break;
	if (i == count) i = 0;
	if (code == VK_RETURN || code == VK_SPACE) {
		Action(buttons[i].command);
		return;
	}
	if (code != VK_DOWN && code != VK_UP && code != VK_LEFT && code != VK_RIGHT) return;
	if ((code == VK_LEFT || code == VK_RIGHT) && Adjustable(focus)) {
		Adjust(focus,step);
		return;
	}
	if (code == VK_UP || code == VK_DOWN) {
		if (page == MENU && buttons[0].y == buttons[1].y) {
			// A fifth button centres Quit under the two columns.
			if (i == 4) step = step == 1 ? 2 : -1;
			else if (count == 5 && (i+2*step < 0 || i+2*step >= 4)) step = 4-i;
			else step *= 2;
		}
		if (page == COMMANDS) step *= 2;
		if (page == ADDRESS && i < 12) {
			if (i >= 9 && step == 1) i = 11;
			else if (i < 3 && step == -1) i = 0;
			else step *= 3;
		}
	}
	focus = buttons[(i+step+count)%count].command;
	InvalidateRect(window,NULL,FALSE);
}

static void Key(int code, int down)
{
	int bits = 0, alternate = code >= 'A' || code == VK_RETURN;
	int repeat;
	if (!active || code<0 || code>=256) return;
	repeat = pressed[code];
	pressed[code] = down;
	if (down && repeat && !(page != PLAY && code>=VK_LEFT && code<=VK_DOWN)) return;
	if (code == VK_ESCAPE || (code == VK_BACK && page != ADDRESS)) {
		if (down && page != MENU) {
			if (page == PLAY && overview) Action(VIEW);
			else Action(page == PLAY ? EXIT_GAME :
				page == LOBBY || page == RESULTS || page == ERROR_PAGE ? END_GAME : BACK);
		}
		return;
	}
	if (page != PLAY) {
		if (!down) return;
		if (page == ADDRESS && (code == VK_BACK || (code >= '0' && code <= '9') ||
				code == 190 || code == 110)) {
			focus = CONNECT;
			Action(code == VK_BACK ? '<' : code > '9' ? '.' : code);
		} else Navigate(code);
		return;
	}
	if (down && (code == 'C' || code == VK_F1 || code == VK_F2)) {
		overview = 0;
		Show(COMMANDS);
		return;
	}
	if (down && code == VK_RETURN && (overview || autoFire)) {
		overview = 0;
		autoFire = 0;
		return;
	}
#ifdef WIN32_PLATFORM_PSPC
	if (code == VK_RETURN) {
		if (down) {
			centreAt = GetTickCount();
			centreHeld = 1;
		} else if (centreHeld) {
			centreHeld = 0;
			if (GetTickCount()-centreAt >= HOLD_MS) Show(COMMANDS);
			else input[0].keys |= IN_FIRE;
		}
		return;
	}
#endif
	switch (code) {
	case VK_LEFT: case 'O': bits=IN_LEFT; break;
	case VK_RIGHT: case 'P': bits=IN_RIGHT; break;
	case VK_UP: case 'Q': bits=IN_FASTER; break;
	case VK_DOWN: case 'A': bits=IN_SLOWER; break;
	case VK_SPACE: case VK_RETURN: bits=IN_FIRE; break;
	case VK_TAB: case 'Z': bits=IN_MINE; break;
	case 'K': case 188: if (down) Action(IN_SIGHT_NEAR); break;
	case 'L': case 190: if (down) Action(IN_SIGHT_FAR); break;
	case 'V': if (down) Action(VIEW); break;
	default:
		if (down) {
			int i;
			for (i=0;i<5;i++) {
				if (code != "TRWGM"[i] && code != '1'+i) continue;
				Build(i+1);
				break;
			}
		}
	}
	if (down) {
		heldKeys[alternate] |= bits;
		input[0].keys |= bits;
	} else heldKeys[alternate] &= ~bits;
	keyBits = heldKeys[0] | heldKeys[1];
#ifndef WIN32_PLATFORM_PSPC
	previousKeys &= keyBits | (autoFire ? IN_FIRE : 0);
#endif
}

static void Timer(void)
{
	DWORD now = GetTickCount();
	DWORD limit = 200;
	int phase;
#ifdef WIN32_PLATFORM_PSPC
	if (centreHeld && now-centreAt >= HOLD_MS) Show(COMMANDS);
#endif
	if (online) {
		phase = NetPoll();
		if (phase == NET_STOPPED) {
			notice = NetStatus();
			NetEnd();
			online = 0;
			if (closePending) PostQuitMessage(0);
			else Show(page == RESULTS && NetFinished() ? RESULTS : ERROR_PAGE);
		} else if (phase == NET_PLAY && page == LOBBY) Show(PLAY);
	}
	now = GetTickCount();
	if ((page == PLAY && active) || (online && (page == PLAY || page == LEAVE || page == COMMANDS))) {
#ifndef WIN32_PLATFORM_PSPC
		// A wide H/PC frame can take several hundred milliseconds.
		if (!online) limit = 1000;
#endif
		if (now-lastTick > limit) lastTick = now-limit;
		while (now-lastTick >= 20 && !game.over) {
#ifndef WIN32_PLATFORM_PSPC
			// Only repeat controls held across frames. Save new taps for
			// the last tick and yield to the window after 100 ms of work.
			int yield = !online && GetTickCount()-now >= 100;
			if (!online && now-lastTick >= 40 && !yield) {
				GameInput past[GAME_MAX_TANKS] = {0};
				past[0].keys = previousKeys & (keyBits | (autoFire ? IN_FIRE : 0));
				game_tick(&game,past);
				lastTick += 20;
				continue;
			}
			previousKeys = keyBits | (autoFire ? IN_FIRE : 0);
#endif
			if (online && !NetReady()) { lastTick = now-20; break; }
			input[0].keys |= keyBits;
			if (autoFire) input[0].keys |= IN_FIRE;
			if (input[0].keys & IN_FIRE) {
				Tank *t = &game.tanks[game_viewer_tank(&game)];
				if (!t->destroyed && !t->shells) Alert("No shells - to base");
			}
			if (online) NetTick(input);
			else game_tick(&game,input);
			input[0].keys = input[0].build = 0;
			lastTick += 20;
#ifndef WIN32_PLATFORM_PSPC
			if (yield) break;
#endif
		}
		AudioFrame(&game,soundOn && active && page == PLAY);
		if (game.over) {
			if (!online && resumed) ClearSolo();
			Show(RESULTS);
		}
	} else lastTick = now;
	if (active && (page == PLAY || page == LOBBY) && now-lastDraw >= (page == PLAY ? 40UL : 250UL)) {
		InvalidateRect(window,NULL,FALSE);
		lastDraw = now;
	}
}

static LRESULT CALLBACK GameWindow(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
	PAINTSTRUCT ps;
	HDC dc;
	switch (msg) {
	case WM_ACTIVATE:
		active = LOWORD(wp) != WA_INACTIVE;
		memset(pressed,0,sizeof(pressed));
		if (!online) lastTick = GetTickCount();
		ClearInput();
		if (active) FitWindow(w);
		else AudioStop();
		return 0;
	case WM_SETTINGCHANGE: FitWindow(w); return 0;
	case WM_SIZE:
		ClearInput();
		width = LOWORD(lp); height = HIWORD(lp);
		scale = width >= 480 && height >= 400 ? 2 : 1;
		wide = width >= 560*scale;
		fieldW = width;
		fieldH = height - (wide ? 12 : 18)*scale;
		if (focus == SCALE_OPTION && !game_scale_available(width,height)) focus = SOUND_OPTION;
		count = 0;
		InvalidateRect(w,NULL,FALSE);
		return 0;
	case WM_PAINT:
		dc = BeginPaint(w,&ps);
		if (window && fieldW >= 128 && fieldH >= 128 && width >= 240*scale && height >= 200*scale) {
			Paint();
			render_present(dc,width,height);
		}
		EndPaint(w,&ps);
		return 0;
	case WM_LBUTTONDOWN: Tap(LOWORD(lp),HIWORD(lp)); return 0;
	case WM_CANCELMODE: ClearInput(); memset(pressed,0,sizeof(pressed)); return 0;
	case WM_KEYDOWN: case WM_KEYUP: Key(wp,msg==WM_KEYDOWN); return 0;
	case WM_TIMER: Timer(); return 0;
	case WM_CLOSE:
		if (page == RESULTS && online) closePending = 1;
		else PostQuitMessage(0);
		return 0;
	}
	return DefWindowProc(w,msg,wp,lp);
}

#ifdef SH3
#define GAME_STYLE WS_VISIBLE
#else
#define GAME_STYLE (WS_VISIBLE | WS_POPUP)
#endif

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPWSTR args, int show)
{
	static WNDCLASS wc;
	MSG msg;
	HWND other;
	HICON smallIcon;
	wc.hInstance = instance;
	wc.lpfnWndProc = GameWindow;
	wc.lpszClassName = L"PalmBolo";
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	other = FindWindow(wc.lpszClassName,NULL);
	if (other) { SetForegroundWindow(other); return 0; }
	wc.hIcon = LoadIcon(instance, MAKEINTRESOURCE(1));
	if (!RegisterClass(&wc)) return 1;
	folder = GetModuleFileName(NULL,path,MAX_PATH);
	while (folder && path[folder-1] != L'\\') folder--;
	SaveFolder(path,folder);
	gameScale = LoadGameScale();
	ResumeSolo(&game);
	setup.numPlayers = 1;
	setup.gameType = GAME_OPEN;
	setup.timeLimit = 5;
	setup.numBots = 3;
	setup.botLevel = BOT_NORMAL;
	setup.hiddenMines = 1;
	window = CreateWindowEx(0,wc.lpszClassName,L"PalmBolo",GAME_STYLE,
		0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),NULL,NULL,instance,NULL);
	if (!window) return 1;
	smallIcon = (HICON)LoadImage(instance, MAKEINTRESOURCE(1), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
	if (!smallIcon) smallIcon = wc.hIcon;
	if (smallIcon) SendMessage(window, WM_SETICON, ICON_SMALL, (LPARAM)smallIcon);
	SetForegroundWindow(window);
	FitWindow(window);
	if (render_init() && SetTimer(window,1,20,NULL)) {
		Show(MENU);
		while (GetMessage(&msg,NULL,0,0) > 0) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		KillTimer(window,1);
		AudioStop();
		if (!online && (page == PLAY || page == LEAVE || page == COMMANDS) &&
		    (resumed || !SaveExists()) && !SaveSolo(&game))
			MessageBox(window,L"Could not save game.",L"PalmBolo",MB_OK);
		if (online) NetEnd();
	} else MessageBox(window,L"Cannot open game screen.",L"PalmBolo",MB_OK);
	render_close();
	DestroyWindow(window);
	if (smallIcon && smallIcon != wc.hIcon) DestroyIcon(smallIcon);
	return 0;
}
