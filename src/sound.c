// Game sounds as short tones from the Sound Manager. Each frame the sounds
// the rules made are sorted near and far by distance from our tank, as
// WinBolo's sounddist.c does, and the most important one is played. Tones
// start with sndCmdFrqOn, which returns at once, and the next step of a
// sound starts from SoundFrame, so the game loop never waits on a tone.
#include "palmbolo.h"
#include "game/game.h"

#define FX_SECTION SEC_UI
#include "effects.h"

static Boolean gOn;         // the app's sound option
static UInt16 gVolume;      // system game sound volume, 0 to sndMaxAmp
static UInt16 gTps;         // system ticks a second
static UInt8 gFx;           // sound playing, FX_NONE when quiet
static UInt8 gStep;         // its step playing now
static UInt32 gStepEnd;     // system tick its step ends

static void SEC_UI Quiet(void)
{
	SndCommandType c;

	MemSet(&c, sizeof(c), 0);
	c.cmd = sndCmdQuiet;
	SndDoCmd(0, &c, true);
}

// Starts step gStep of gFx, or ends the sound when there are no more.
static void SEC_UI PlayStep(UInt32 now)
{
	const Tone *t;
	SndCommandType c;
	UInt32 ticks;

	if (gStep >= kSteps || kRecipe[gFx].step[gStep].ms == 0) {
		gFx = FX_NONE;
		return;
	}
	t = &kRecipe[gFx].step[gStep];
	ticks = ((UInt32)t->ms * gTps + 999) / 1000;
	gStepEnd = now + (ticks ? ticks : 1);
	if (t->freq == 0 || t->amp == 0) {
		Quiet();
		return;
	}
	MemSet(&c, sizeof(c), 0);
	c.cmd = sndCmdFrqOn;
	c.param1 = t->freq;
	c.param2 = t->ms;
	c.param3 = (UInt16)(((UInt32)t->amp * gVolume) / sndMaxAmp);
	if (c.param3 == 0)
		return;
	SndDoCmd(0, &c, true);
}

void SEC_UI SoundOpen(UInt16 ticksPerSecond)
{
	UInt32 rom = 0;

	gTps = ticksPerSecond;
	gFx = FX_NONE;
	FtrGet(sysFtrCreator, sysFtrNumROMVersion, &rom);
	// The volume preference and sndCmdFrqOn came with OS 3.0. Before that
	// there is only on or off, and no tone that doesn't block.
	if (rom >= sysMakeROMVersion(3, 0, 0, sysROMStageRelease, 0))
		gVolume = (UInt16)PrefGetPreference(prefGameSoundVolume);
	else
		gVolume = 0;
	if (gVolume > sndMaxAmp)
		gVolume = sndMaxAmp;
	LOG(("sound %s, game volume %d", gOn ? "on" : "off", (Int16)gVolume));
}

void SEC_UI SoundSetOn(Boolean on)
{
	gOn = on;
	if (!on && gFx != FX_NONE) {
		Quiet();
		gFx = FX_NONE;
	}
}

Boolean SEC_UI SoundIsOn(void)
{
	return gOn;
}

void SEC_UI SoundStop(void)
{
	if (gFx != FX_NONE)
		Quiet();
	gFx = FX_NONE;
}

void SEC_UI SoundFrame(const GameState *g)
{
	GameSound ev[GAME_MAX_SOUNDS];
	UInt8 i, n, fx, best = FX_NONE, viewer = game_viewer();
	UInt32 now = TimGetTicks();

	n = game_take_sounds(ev, GAME_MAX_SOUNDS);
	if (gOn && gVolume > 0 && n > 0 && g->numTanks > 0) {
		const Tank *k = &g->tanks[game_viewer_tank(g)];
		UInt8 vx = (UInt8)(k->x >> 8), vy = (UInt8)(k->y >> 8);

		for (i = 0; i < n; i++) {
			if (ev[i].kind >= SND_KINDS)
				continue;
			fx = Effect(&ev[i], viewer, vx, vy);
			if (kRecipe[fx].priority > kRecipe[best].priority)
				best = fx;
		}
		if (best != FX_NONE &&
		    (gFx == FX_NONE || kRecipe[best].priority >= kRecipe[gFx].priority)) {
#ifndef QUIET_TICKS
			LOG(("sound fx %d from %d events", (Int16)best, (Int16)n));
#endif
			gFx = best;
			gStep = 0;
			PlayStep(now);
			return;
		}
	}
	if (gFx != FX_NONE && (Int32)(now - gStepEnd) >= 0) {
		gStep++;
		PlayStep(now);
	}
}
