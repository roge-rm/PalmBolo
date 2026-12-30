// Feed CE window events to the real menu, controls and solo game clock.
#include <assert.h>
#include <stdio.h>
#include <windows.h>
#include <wchar.h>

// The second map disappears between directory lookup and opening the file.
static int files, fileIndex;
static int findMap(WIN32_FIND_DATA *d)
{
	if (fileIndex>=files) return 0;
	d->dwFileAttributes=0;
	wcscpy(d->cFileName,fileIndex++ ? L"Missing.map" : L"Extra.map");
	return 1;
}
#undef FindFirstFile
#undef FindNextFile
#undef CreateFile
#undef GetFileSize
#undef ReadFile
#define FindFirstFile(p,d) (fileIndex=0,findMap(d) ? 1 : INVALID_HANDLE_VALUE)
#define FindNextFile(f,d) findMap(d)
#define CreateFile(p,...) (wcscmp(p,L"Extra.map") ? INVALID_HANDLE_VALUE : 1)
#define GetFileSize(...) builtinSize[1]
#define ReadFile(f,d,n,r,o) (memcpy(d,builtinData[1],n),*(r)=n,1)
#include "../src/ce/main.c"

void SaveFolder(const WCHAR *p, int len) {}
static int storedScale, scaleWrites;
int LoadGameScale(void) { return storedScale; }
void SaveGameScale(int value) { storedScale=value; scaleWrites++; }
static int saved = 1;
int SaveExists(void) { return saved; }
int ResumeSolo(GameState *g) { return 0; }
int SaveSolo(GameState *g) { return 1; }
void ClearSolo(void) {}
void AudioFrame(const GameState *g, int enabled) {}
void AudioStop(void) {}
int NetHost(GameState *g,const uint8_t *p,uint16_t len,const GameSetup *opts,int teams,const char *name)
{
	if (mapIndex < BUILTIN_MAPS) {
		assert(p==builtinData[mapIndex] && len==builtinSize[mapIndex]);
		assert(!strcmp(name,builtinNames[mapIndex]));
	} else assert(p==custom && len==builtinSize[1] && !memcmp(p,builtinData[1],len));
	return 1;
}
int NetJoin(GameState *g,const char *addr) { return 1; }
int NetStart(void) { return 1; }
static int canStart = 1;
int NetCanStart(void) { return canStart; }
static int netPhase = NET_LOBBY;
static int finished = 1;
int NetFinished(void) { return finished; }
int NetPoll(void) { return netPhase; }
int NetReady(void) { return 0; }
void NetTick(const GameInput *in) { assert(0); }
void NetEnd(void) {}
const char *NetStatus(void) { return "Waiting for players"; }
int NetSlot(void) { return 1; }
int NetIsHost(void) { return canStart; }
static const char *roster[] = {"Palm","Windows CE",""};
int NetPlayers(void) { return *roster[2] ? 3 : 2; }
int NetBots(void) { return 8-NetPlayers(); }
int NetTeams(void) { return 1; }
const char *NetMapName(void) { return "Everard Island"; }
const char *NetName(int slot) { return slot < NetPlayers() ? roster[slot] : ""; }
int NetMapPercent(int slot) { return slot == 0 ? 100 : -1; }
int render_init(void) { return 1; }
void render_close(void) {}
void render_present(HDC dc,int w,int h) { assert(w==width && h==height); }
static int drawnScale, scaleLabel;
void render_game(int w,int h,GameState *g,int player,int zoom)
{
	assert(w==fieldW && h==fieldH);
	drawnScale=zoom;
}
void render_overview(int w,int h,GameState *g,int player)
{
	assert(w==fieldW && h==fieldH);
	drawnScale=-1;
}
void draw_title(int x,int y,int w,int h)
{
	assert(page==MENU && h>0 && w*222>=h*320-222);
	draw_rect(x,y,w,h,0);
}
void draw_rect(int x,int y,int w,int h,int white)
{
	assert(w > 0 && h > 0 && x >= 0 && y >= 0 && x+w <= width && y+h <= height);
}
void draw_text(int x,int y,const char *s,int size)
{
	if (*s) draw_rect(x,y,6*size*strlen(s),8*size,0);
}

void draw_icon(int x,int y,int size,int index)
{
	assert(index >= 0 && index < 16 && (size == 8 || size == 16 || size == 32));
	draw_rect(x,y,size,size,0);
}
static int thumbs, scores;
static char localStats[5][20];
void draw_thumb(int x,int y,int size,const uint8_t *pixels)
{
	assert(page==NEW_MATCH && pixels && size>=64*scale);
	thumbs++;
	draw_rect(x,y,size,size,0);
}
void draw_label(int x,int y,const char *s,int size,int ink,int paper)
{
	assert(size>=1 && size<=4);
	if (page==SETTINGS && !strcmp(s,"Game scale")) {
		assert(size==2*scale && buttons[count-1].command==SCALE_OPTION);
		scaleLabel=1;
	}
	if (page==COMMANDS && ink==UI_INK) assert(size==2*scale);
	if (page==RESULTS && paper==UI_GOLD && scores<5) {
		assert(strlen(s)<sizeof(localStats[0]));
		strcpy(localStats[scores++],s);
	}
	draw_text(x,y,s,size);
}

#define event(msg,w,l) GameWindow(window,msg,w,l)
#define xy(x,y) ((x) | ((y)<<16))

static void press(int command)
{
	event(WM_PAINT,0,0);
	for (int i=0; i<count; i++) {
		Button b=buttons[i];
		if (b.command != command) continue;
		event(WM_LBUTTONDOWN,0,xy(b.x+b.w/2,b.y+b.h/2));
		event(WM_LBUTTONUP,0,0);
		return;
	}
	assert(0);
}

static void layout(int w,int h)
{
	event(WM_SIZE,0,xy(w,h));
	assert(fieldW >= 128 && fieldW <= w && fieldH >= 128 && fieldH <= h);
	assert(fieldW == w);
	for (int screen=MENU; screen<=COMMANDS; screen++) {
		Show(screen);
		thumbs = 0;
		scaleLabel = 0;
		event(WM_PAINT,0,0);
		if (screen==SETTINGS) {
			assert(scaleLabel==(w>=400 && h>=400));
			assert(count==7+scaleLabel && buttons[count-1].command==BACK);
		}
		if (screen==NEW_MATCH) assert(thumbs==1 && focus==SOLO);
		if (screen==PLAY) {
			assert(!count && (height-fieldH==(wide ? 12 : 18)*scale));
			event(WM_LBUTTONDOWN,0,xy(50,50));
			event(WM_MOUSEMOVE,0,xy(90,30));
			assert(!input[0].keys && !input[0].build);
			autoFire=1; Alert("Trees - gather wood");
			event(WM_PAINT,0,0);
			continue;
		}
		assert(count && count<=24);
		for (int i=0;i<count;i++) {
			Button b=buttons[i];
			assert(b.x>=0 && b.y>=0 && b.w>0 && b.h>0);
			assert(b.x+b.w<=w && b.y+b.h<=h);
		}
		if (screen==COMMANDS || screen==LEAVE)
			for (int i=0;i<count;i++) assert(buttons[i].y+buttons[i].h<=fieldH);
		for (int i=0; i<count; i++) for (int j=0; j<i; j++) {
			Button a=buttons[i], b=buttons[j];
			assert(a.x+a.w<=b.x || b.x+b.w<=a.x || a.y+a.h<=b.y || b.y+b.h<=a.y);
		}
	}
}

static void key(int code)
{
	event(WM_PAINT,0,0);
	event(WM_KEYDOWN,code,0);
	event(WM_KEYUP,code,0);
}

static void checkScale(int expected)
{
	drawnScale=-2;
	event(WM_PAINT,0,0);
	assert(drawnScale==expected);
}

static void scaleControls(void)
{
	Show(PLAY);
	event(WM_SIZE,0,xy(640,548)); checkScale(2);
	event(WM_SIZE,0,xy(640,547)); checkScale(1);
	event(WM_SIZE,0,xy(480,640)); checkScale(1);
	Show(MENU);
	press(OPTIONS);
	key(VK_UP); assert(focus==BACK);
	key(VK_UP); assert(focus==SCALE_OPTION && !scaleWrites);
	key(VK_RIGHT); assert(storedScale==2 && focus==SCALE_OPTION);
	key(VK_LEFT); assert(storedScale==1);
	key(VK_RETURN); assert(storedScale==2);
	event(WM_SIZE,0,xy(640,454));
	assert(focus==SCALE_OPTION);
	press(SCALE_OPTION); assert(storedScale==1);
	press(SCALE_OPTION); assert(storedScale==2 && scaleWrites==5);
	event(WM_SIZE,0,xy(640,240));
	assert(focus==SOUND_OPTION);
	key(VK_DOWN); assert(focus==BACK);
	key(VK_RETURN); assert(page==MENU);

	gameScale=0;
	assert(!WinMain(1,0,NULL,1));
	press(NEW_GAME); press(SOLO);
	checkScale(0);
	event(WM_SIZE,0,xy(480,640)); checkScale(2);
	assert(scale==2 && fieldH==604);
	key('V'); checkScale(-1);
	key('V'); checkScale(2);
	event(WM_SIZE,0,xy(640,480)); checkScale(2);
	key(VK_F1); assert(page==COMMANDS); checkScale(2);
	key(VK_ESCAPE); key(VK_ESCAPE); assert(page==LEAVE); checkScale(2);
	press(DISCARD);
	press(NEW_GAME); press(OPTIONS); press(SCALE_OPTION);
	press(BACK); press(SOLO); checkScale(1);
	event(WM_SIZE,0,xy(640,548)); checkScale(1);
	assert(storedScale==1 && scaleWrites==6);
	event(WM_SIZE,0,xy(240,320));
}

int main(void)
{
	assert(!WinMain(1,0,NULL,1));
	assert(taskIcon==16 && releasedIcon==taskIcon);
	assert(setup.gameType==GAME_OPEN && setup.timeLimit==5);
	event(WM_ACTIVATE,1,0);
	setup.timeLimit=30;
	Begin(SOLO);
	assert(page==PLAY);
	layout(240,200); layout(480,400);
	layout(440,440); layout(480,440); layout(240,214); layout(240,240); layout(320,320); layout(480,480); layout(640,200);
	layout(240,400); layout(400,240); layout(480,800); layout(800,480);
	layout(640,214); layout(640,240); layout(640,454); layout(640,480);
	layout(480,640); layout(320,240); layout(240,320);
	scaleControls();
	saved = 0;
	Show(MENU);
	event(WM_PAINT,0,0);
	assert(count==4 && focus==NEW_GAME && buttons[0].command==NEW_GAME);
	saved = 1;
	event(WM_SIZE,0,xy(320,240));
	event(WM_PAINT,0,0);
	assert(count==5 && focus==NEW_GAME && buttons[0].command==RESUME_GAME);
	key(VK_DOWN); assert(focus==OPTIONS);
	key(VK_DOWN); assert(focus==QUIT);
	key(VK_DOWN); assert(focus==NEW_GAME);
	key(VK_LEFT); assert(focus==RESUME_GAME);
	event(WM_SIZE,0,xy(240,320));
	key(VK_DOWN); assert(focus==NEW_GAME);
	press(JOIN); press('1'); press('.'); press('2'); press('<');
	assert(!strcmp(ip,"1."));
	press(BACK); press(OPTIONS); press(TEAMS); press(BACK); press(NEW_GAME);
	assert(page==NEW_MATCH && preview && focus==SOLO);
	for (int i=0;i<BUILTIN_MAPS;i++) {
		assert(mapIndex==i && preview && !strcmp(mapName,builtinNames[i]));
		press(HOST); assert(page==LOBBY);
		key(VK_ESCAPE); press(NEW_GAME);
		press(SOLO); assert(page==PLAY && game.map.numStarts==builtinData[i][11]);
		key(VK_ESCAPE); press(DISCARD); press(NEW_GAME);
		press(MAP);
	}
	assert(!mapIndex && !strcmp(mapName,"Everard Island"));
	NextMap(-1); assert(mapIndex==BUILTIN_MAPS-1 && preview);
	files=2;
	press(MAP); assert(mapIndex==BUILTIN_MAPS && preview && !strcmp(mapName,"Extra.map"));
	press(HOST); assert(page==LOBBY);
	key(VK_ESCAPE); press(NEW_GAME);
	press(MAP); assert(mapIndex==BUILTIN_MAPS+1 && !strcmp(mapName,"Missing.map"));
	assert(!preview && *notice);
	press(SOLO);
	assert(page==NEW_MATCH && !preview && *notice);
	press(MAP);
	assert(!mapIndex && preview && !*notice);
	NextMap(-1); assert(mapIndex==BUILTIN_MAPS+1 && !preview);
	NextMap(-1); assert(mapIndex==BUILTIN_MAPS && preview);
	NextMap(-1); assert(mapIndex==BUILTIN_MAPS-1 && preview);
	files=0;
	press(MAP); assert(!mapIndex && preview);
	press(BOTS); assert(setup.numBots==4);
	event(WM_SIZE,0,xy(320,240));
	key(VK_LEFT); assert(focus==BOTS && setup.numBots==3);
	key(VK_DOWN); assert(focus==OPTIONS);
	key(VK_RETURN); press(LEVEL); key(VK_LEFT); assert(setup.botLevel==BOT_NORMAL);
	key(VK_ESCAPE); assert(page==NEW_MATCH && focus==SOLO);
	key(VK_RIGHT); assert(focus==HOST);
	key(VK_RETURN); assert(page==LOBBY && online);
	key(VK_ESCAPE); assert(page==MENU && !online);
	key(VK_RETURN); assert(page==NEW_MATCH);
	event(WM_SIZE,0,xy(240,320));
	press(SOLO);
	assert(page==PLAY && teams && !game.tick);
	key('R');
	assert(input[0].build==BUILD_ROAD);
	event(WM_KEYDOWN,'Q',0); event(WM_KEYDOWN,'O',0); key(VK_SPACE);
	assert(input[0].keys==(IN_FASTER|IN_LEFT|IN_FIRE));
	nowMs=19; Timer(); assert(!game.tick);
	nowMs=20; Timer(); assert(game.tick==1 && !input[0].build);
	event(WM_KEYDOWN,VK_UP,0);
	event(WM_KEYUP,'Q',0); assert(keyBits==(IN_LEFT|IN_FASTER));
	event(WM_KEYUP,VK_UP,0); assert(keyBits==IN_LEFT);
	event(WM_ACTIVATE,0,0); nowMs+=1000; Timer();
	assert(game.tick==1 && !keyBits);
	event(WM_ACTIVATE,1,0);
	event(WM_KEYDOWN,'3',0); assert(input[0].build==BUILD_WALL);
	event(WM_KEYDOWN,'V',0); assert(overview);
	key(VK_RETURN);
	assert(!overview);
	key(VK_ESCAPE); assert(page==LEAVE);
	nowMs+=20; Timer(); assert(game.tick==1);
	key(VK_RETURN); nowMs+=40; Timer(); assert(game.tick==3);
	event(WM_KEYDOWN,VK_LEFT,0);
	event(WM_SIZE,0,xy(320,240));
	assert(!keyBits && !input[0].keys);
	event(WM_KEYUP,VK_LEFT,0);
	key('C'); assert(page==COMMANDS);
	key(VK_ESCAPE); assert(page==PLAY);
	key(VK_F1); assert(page==COMMANDS);
	key(VK_DOWN); key(VK_RIGHT); key(VK_RETURN);
	assert(page==PLAY && autoFire && !keyBits);
	nowMs+=20; Timer();
	assert(game.tanks[0].shells<40);
	key(VK_RETURN); assert(!autoFire);
	key(VK_F2); key(VK_DOWN); key(VK_RETURN);
	assert(page==PLAY && input[0].keys==IN_MINE);
	nowMs+=20; Timer();
	key(VK_F1); key(VK_UP); key(VK_UP); key(VK_RETURN);
	assert(page==PLAY && input[0].build==BUILD_WALL);
	key(VK_F1); key(VK_DOWN); key(VK_DOWN); key(VK_RETURN);
	assert(input[0].keys==IN_SIGHT_NEAR && input[0].build==BUILD_WALL);
	nowMs+=20; Timer();
	key(VK_F1); key(VK_RIGHT); key(VK_RETURN);
	assert(page==PLAY && overview);
	key(VK_RETURN); assert(!overview && !input[0].keys);
#ifdef WIN32_PLATFORM_PSPC
	event(WM_KEYDOWN,VK_RETURN,0);
	nowMs+=499; Timer(); assert(page==PLAY && !input[0].keys);
	event(WM_KEYUP,VK_RETURN,0); assert(input[0].keys==IN_FIRE);
	nowMs+=20; Timer(); assert(!input[0].keys);
	event(WM_KEYDOWN,VK_RETURN,0);
	nowMs+=500; Timer(); assert(page==COMMANDS && !input[0].keys);
	event(WM_PAINT,0,0);
	event(WM_KEYDOWN,VK_RETURN,0); assert(page==COMMANDS);
	event(WM_KEYUP,VK_RETURN,0);
	key(VK_RETURN); assert(page==PLAY && !input[0].keys);
	event(WM_KEYDOWN,VK_RETURN,0);
	event(WM_ACTIVATE,0,0);
	event(WM_ACTIVATE,1,0);
	event(WM_KEYUP,VK_RETURN,0);
	assert(page==PLAY && !input[0].keys);
#endif
	game.tanks[0].shells=0;
	key(VK_SPACE); nowMs+=20; Timer();
	assert(strstr(Status(&game.tanks[0]),"No shells"));
	mapstore_set(121,121,TERRAIN_RIVER);
	Order(BUILD_ROAD,121,121);
	assert(strstr(Status(game.tanks),"Bridge"));
	mapstore_set(121,121,TERRAIN_MINE_FOREST);
	Order(BUILD_WALL,121,121);
	assert(strstr(Status(game.tanks),"gather wood"));
	key(VK_F2); key(VK_LEFT); key(VK_RETURN); assert(page==LEAVE);
	key(VK_UP); key(VK_RETURN); assert(page==MENU);
	assert(width==320 && height==240 && focus==NEW_GAME);
	key(VK_DOWN); assert(focus==OPTIONS);
	key(VK_LEFT);
	assert(focus==JOIN); key(VK_RETURN); assert(page==ADDRESS);
	key(VK_DOWN); key(VK_RIGHT); key(VK_RETURN);
	assert(!strcmp(ip,"1.5"));
	key(VK_UP); key(VK_UP); key(VK_RETURN); assert(page==MENU);
	event(WM_PAINT,0,0);
	event(WM_KEYDOWN,VK_RETURN,0); event(WM_KEYUP,VK_RETURN,0); assert(page==NEW_MATCH);
	event(WM_KEYDOWN,VK_RETURN,0); assert(page==PLAY);
	event(WM_KEYDOWN,VK_RETURN,0); event(WM_KEYUP,VK_RETURN,0);
	assert(!keyBits && !input[0].keys);
#ifndef WIN32_PLATFORM_PSPC
	nowMs+=440;
	event(WM_KEYDOWN,VK_SPACE,0);
	Timer();
	assert(game.tick==22 && game.tanks[0].shells==39);
	event(WM_KEYUP,VK_SPACE,0);
	nowMs+=2400; Timer();
	assert(game.tick==72 && game.tanks[0].shells==39);
	event(WM_ACTIVATE,0,0);
	nowMs+=5000;
	event(WM_ACTIVATE,1,0);
	Timer(); assert(game.tick==72);
#endif
	{
		char buf[24];
		roster[1] = roster[2] = "Guest";
		assert(!strcmp(PlayerName(0,buf,228),"Palm"));
		assert(!strcmp(PlayerName(1,buf,228),"Guest 2"));
		assert(!strcmp(PlayerName(2,buf,72),"Guest 3"));
		roster[1] = roster[2] = "Northern Lights";
		assert(!strcmp(PlayerName(2,buf,228),"Northern Lights 3"));
		assert(!strcmp(PlayerName(1,buf,72),"Northern L 2"));
		roster[1] = "Windows CE";
		roster[2] = "";
	}
	Show(LOBBY);
	canStart = 0; event(WM_PAINT,0,0); assert(focus==END_GAME);
	canStart = 1; event(WM_PAINT,0,0); assert(focus==START);
	key(VK_DOWN); event(WM_PAINT,0,0); assert(focus==END_GAME);
	key(VK_UP); event(WM_PAINT,0,0); assert(focus==START);
	canStart = 0; event(WM_PAINT,0,0); assert(focus==END_GAME);
	online = 1;
	netPhase = NET_PLAY;
	Timer();
	assert(page==PLAY && networkMatch);
	game_set_viewer(1);
	game.tanks[1].kills = 12;
	game.tanks[1].deaths = 3;
	game.map.numBases = game.map.numPills = 2;
	for (int i=0;i<2;i++) {
		game.map.bases[i].active = i;
		game.map.pills[i].active = 0;
		game.map.bases[i].owner = game.map.pills[i].owner = game.tanks[1].player;
	}
	scores = 0;
	game.over = 1;
	Show(COMMANDS);
	Timer();
	assert(page == RESULTS && online);
	event(WM_PAINT,0,0);
	assert(scores==5 && !strcmp(localStats[0],"Windows CE"));
	assert(!strcmp(localStats[1],"12") && !strcmp(localStats[2],"3"));
	assert(!strcmp(localStats[3],"1") && !strcmp(localStats[4],"0"));
	assert(!count);
	event(WM_KEYDOWN,VK_BACK,0);
	assert(page == RESULTS && online);
	netPhase = NET_STOPPED;
	Timer();
	assert(page == RESULTS && !online);
	press(END_GAME);
	assert(page == MENU);
	online = 1;
	finished = 0;
	Show(RESULTS);
	Timer();
	assert(page == ERROR_PAGE && !online);
	puts("CE controls and layouts OK");
}
