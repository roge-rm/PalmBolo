#ifndef CE_SAVE_TEST
#include <windows.h>
#endif
#define BANKS 1
#include "../../host/mapstore_host.c"
#include "save.h"
#include "util.h"

// Alternate two complete saves so a short write leaves the last one intact.
// The game state has no pointers. Only load saves made with this layout.
typedef struct SaveHeader {
	uint32_t version, size, generation;
} SaveHeader;

enum { SCALE_FILE = 2 };
static WCHAR files[3][MAX_PATH];
static uint32_t latest;
static int slot;

void SaveFolder(const WCHAR *path, int length)
{
	static const WCHAR names[][15] = { L"PalmBolo-A.sav", L"PalmBolo-B.sav", L"PalmBolo.cfg" };
	int i;
	latest = 0;
	for (i = 0; i < 3; i++) {
		files[i][0] = 0;
		if (!path || length <= 0 || length > MAX_PATH - 15) continue;
		memcpy(files[i], path, length * sizeof(WCHAR));
		memcpy(files[i] + length, names[i], sizeof(names[i]));
	}
}

int LoadGameScale(void)
{
	HANDLE f;
	DWORD done;
	char value[2];
	int ok;
	if (!files[SCALE_FILE][0]) return 0;
	f = CreateFile(files[SCALE_FILE], GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
	if (f == INVALID_HANDLE_VALUE) return 0;
	// Read one extra byte to reject anything longer than a single digit.
	ok = ReadFile(f,value,sizeof(value),&done,NULL) && done == 1;
	if (!CloseHandle(f) || !ok || (value[0] != '1' && value[0] != '2')) return 0;
	return value[0] - '0';
}

void SaveGameScale(int value)
{
	HANDLE f;
	DWORD done;
	char digit;
	if (!files[SCALE_FILE][0] || (value != 1 && value != 2)) return;
	f = CreateFile(files[SCALE_FILE], GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
	if (f == INVALID_HANDLE_VALUE) return;
	digit = (char)('0' + value);
	(void)WriteFile(f,&digit,1,&done,NULL);
	(void)CloseHandle(f);
}

static int Transfer(HANDLE f, int writing, void *p, DWORD n, uint32_t *crc)
{
	DWORD done;
	if (writing ? !WriteFile(f,p,n,&done,NULL) : !ReadFile(f,p,n,&done,NULL)) return 0;
	if (done != n) return 0;
	if (crc) *crc = util_crc(*crc, (uint8_t *)p, (uint16_t)n);
	return 1;
}

static int Snapshot(GameState *g, int index, int writing)
{
	SaveHeader h;
	uint32_t crc = 0xffffffffU, check;
	HANDLE f;
	int ok;
	if (!files[index][0] || sizeof(*g) > 65535) return 0;
	f = CreateFile(files[index], writing ? GENERIC_WRITE : GENERIC_READ,
		0, NULL, writing ? CREATE_ALWAYS : OPEN_EXISTING, 0, NULL);
	if (f == INVALID_HANDLE_VALUE) return 0;
	h.version = 0x50425301;
	h.size = sizeof(*g);
	h.generation = latest + 1;
	ok = Transfer(f,writing,&h,sizeof(h),&crc) &&
		h.version == 0x50425301 && h.size == sizeof(*g) && h.generation > latest &&
		Transfer(f,writing,g,sizeof(*g),&crc) &&
		Transfer(f,writing,gMap,32768,&crc) &&
		Transfer(f,writing,gMap+128,32768,&crc) &&
		Transfer(f,writing,gFlag,FLAG_BYTES,&crc);
	check = crc;
	ok = ok && Transfer(f,writing,&check,sizeof(check),NULL) && check == crc;
	if (!CloseHandle(f) || !ok || !g->numTanks || g->numTanks > GAME_MAX_TANKS || g->over) return 0;
	latest = h.generation;
	slot = index;
	return 1;
}

int SaveExists(void) { return latest != 0; }

int SaveSolo(GameState *g)
{
	return Snapshot(g, slot ^ 1, 1);
}

int ResumeSolo(GameState *g)
{
	int first = slot;
	mapstore_open(TERRAIN_DEEP_SEA);
	latest = 0;
	Snapshot(g,first,0);
	// A damaged newer file can overwrite part of the first state.
	if (!Snapshot(g,first ^ 1,0) && latest) {
		latest = 0;
		Snapshot(g,first,0);
	}
	if (latest) game_set_viewer(0);
	return SaveExists();
}

void ClearSolo(void)
{
	if (latest) {
		DeleteFile(files[0]);
		DeleteFile(files[1]);
		latest = 0;
	}
}
