// The CE file calls use local files in the test's build directory.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <stdint.h>
typedef wchar_t WCHAR;
typedef uint32_t DWORD;
typedef FILE *HANDLE;
#define MAX_PATH 260
#define INVALID_HANDLE_VALUE NULL
#define GENERIC_WRITE 1
#define GENERIC_READ 0
#define CREATE_ALWAYS 1
#define OPEN_EXISTING 0
#define CloseHandle(f) (fclose(f) == 0)
#define DeleteFile(name) remove(filename(name))
#define ReadFile(f,p,n,done,unused) ((*(done) = fread(p,1,n,f)), !ferror(f))
#define WriteFile(f,p,n,done,unused) ((*(done) = fwrite(p,1,n,f)) == (n))
#define CreateFile(name,mode,share,attr,create,flags,unused) fopen(filename(name), (mode) ? "wb" : "rb")
#define CE_SAVE_TEST
static const char *filename(const WCHAR *name)
{
	if (wcscmp(name,L"test/PalmBolo.cfg") == 0) return "build/cesavetest.cfg";
	if (wcscmp(name,L"test/PalmBolo-A.sav") == 0) return "build/cesavetest-a.sav";
	assert(wcscmp(name,L"test/PalmBolo-B.sav") == 0);
	return "build/cesavetest-b.sav";
}
#include "../src/ce/mapstore.c"

static void TestScale(void)
{
	const char *cfg = filename(L"test/PalmBolo.cfg");
	FILE *f;
	remove(cfg);
	assert(!LoadGameScale());
	SaveGameScale(1);
	assert(LoadGameScale() == 1);
	SaveGameScale(2);
	SaveGameScale(0);
	SaveGameScale(3);
	assert(LoadGameScale() == 2 && !SaveExists());
	SaveFolder(L"",0);
	SaveGameScale(1);
	assert(!LoadGameScale());
	SaveFolder(L"test/",MAX_PATH);
	SaveGameScale(1);
	assert(!LoadGameScale());
	SaveFolder(L"test/",5);
	assert(LoadGameScale() == 2);
	f = fopen(cfg,"wb");
	assert(f);
	fputc('3',f);
	fclose(f);
	assert(!LoadGameScale());
	f = fopen(cfg,"wb");
	assert(f);
	fputs("12",f);
	fclose(f);
	assert(!LoadGameScale());
	f = fopen(cfg,"wb");
	assert(f);
	fclose(f);
	assert(!LoadGameScale());
}

int main(void)
{
	static GameState game;
	FILE *f;
	GameSetup setup = {0};
	GameInput input[GAME_MAX_TANKS] = {{0}};
	MapMemory memory;
	MapSource source;
	static uint8_t bytes[65535];
	uint32_t sum;
	size_t len;
	f = fopen("res/everard.map","rb");
	assert(f);
	len = fread(bytes,1,sizeof(bytes),f);
	fclose(f);
	SaveFolder(L"test/",5);
	TestScale();
	mapstore_open(TERRAIN_DEEP_SEA);
	map_source_memory(&source,&memory,bytes,len);
	assert(map_parse(&game.map,&source) == MAP_OK);
	setup.numPlayers = 1;
	setup.numBots = 3;
	setup.botLevel = BOT_NORMAL;
	game_init(&game,123,&setup);
	while (game.tick < 200) game_tick(&game,input);
	mapstore_set_flag(MS_SEEN,255,255,1);
	sum = game_checksum(&game);
	assert(SaveSolo(&game));
	game_tick(&game,input);
	assert(SaveSolo(&game));
	SaveGameScale(2);
	assert(SaveExists());
	SaveFolder(L"test/",5);
	assert(ResumeSolo(&game) && game.tick == 201);
	f = fopen(filename(files[slot]),"r+b");
	assert(f);
	assert(!fseek(f,-5,SEEK_END));
	{ int old = fgetc(f); assert(!fseek(f,-5,SEEK_END)); fputc(old ^ 1,f); }
	fclose(f);
	game_set_viewer(1);
	mapstore_open(0);
	assert(ResumeSolo(&game) && game.tick == 200);
	assert(!game_viewer() && game_checksum(&game) == sum);
	assert(mapstore_flags(MS_SEEN)[8191] & 128);
	assert(SaveSolo(&game));
	f = fopen(filename(files[slot]),"wb");
	assert(f);
	fclose(f);
	assert(ResumeSolo(&game) && game_checksum(&game) == sum);
	ClearSolo();
	assert(!SaveExists() && !ResumeSolo(&game));
	assert(LoadGameScale() == 2);
	remove(filename(L"test/PalmBolo.cfg"));
	puts("CE saves: resume, recover corrupt or interrupted writes and keep game scale");
	return 0;
}
