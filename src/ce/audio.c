#include <windows.h>
#include <mmsystem.h>
#include <string.h>
#include "audio.h"
#define FX_SECTION
#include "effects.h"

#define RATE 11025

// PlaySound retains the buffer until the sound ends. Alternate two buffers
// so a higher priority sound can interrupt one that's still playing.
static DWORD wave[2][12 + RATE * kSteps * 255 / 4000];
static int bank, priority;
static DWORD started, duration;

static void Clip(const Recipe *recipe, DWORD now)
{
	DWORD *w = wave[bank];
	uint8_t *samples = (uint8_t *)(w + 11);
	unsigned i, j, n = 0;
	for (i = 0; i < kSteps; i++) {
		const Tone *t = recipe->step + i;
		unsigned phase = 0, count = RATE * t->ms / 1000;
		for (j = 0; j < count; j++) {
			samples[n++] = (uint8_t)(phase < RATE / 2 ? 128 + t->amp : 128 - t->amp);
			phase += t->freq;
			if (phase >= RATE) phase -= RATE;
		}
	}
	// Little endian PCM, 8-bit mono.
	memcpy(w, "RIFF    WAVEfmt ", 16);
	w[1] = 36 + n + (n & 1);
	w[4] = 16;
	w[5] = 0x10001;
	w[6] = w[7] = RATE;
	w[8] = 0x80001;
	memcpy(w + 9, "data", 4);
	w[10] = n;
	if (n & 1) samples[n] = 0;
	if (PlaySoundW((LPCWSTR)w, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT)) {
		bank ^= 1;
		started = now;
		duration = n * 1000 / RATE;
		priority = recipe->priority;
	}
}

void AudioStop(void)
{
	if (priority) PlaySoundW(NULL, NULL, 0);
	priority = 0;
}

void AudioFrame(const GameState *g, int enabled)
{
	GameSound events[GAME_MAX_SOUNDS];
	int i, best = FX_NONE, count = game_take_sounds(events, GAME_MAX_SOUNDS);
	const Tank *t = &g->tanks[game_viewer_tank(g)];
	DWORD now = GetTickCount();
	if (!enabled) return;
	for (i = 0; i < count; i++) {
		int fx = Effect(events + i, game_viewer(), (uint8_t)(t->x >> 8), (uint8_t)(t->y >> 8));
		if (kRecipe[fx].priority > kRecipe[best].priority) best = fx;
	}
	if (best && (now - started >= duration || kRecipe[best].priority >= priority))
		Clip(&kRecipe[best], now);
}
