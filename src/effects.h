// Tone recipes and distance rules shared by Palm and Windows.
#define kSoftRange  15      // map squares: further plays the far sound
#define kNoneRange  40      // map squares: this far or more plays nothing
#define kSteps      3

// What can be played: WinBolo's sound effects, plus a base capture.
enum {
	FX_NONE,
	FX_SHOOT_SELF, FX_SHOOT_NEAR, FX_SHOOT_FAR,
	FX_TREE_NEAR, FX_TREE_FAR,
	FX_BUILDING_NEAR, FX_BUILDING_FAR,
	FX_HIT_SELF, FX_HIT_NEAR, FX_HIT_FAR,
	FX_BUBBLES,
	FX_SINK_NEAR, FX_SINK_FAR,
	FX_BIG_NEAR, FX_BIG_FAR,
	FX_MINE_NEAR, FX_MINE_FAR,
	FX_LAY_MINE,
	FX_FARM_NEAR, FX_FARM_FAR,
	FX_BUILD_NEAR, FX_BUILD_FAR,
	FX_DIE_NEAR, FX_DIE_FAR,
	FX_CAPTURE,
	FX_COUNT
};

// A tone: frequency in Hz (0 is a rest), length in ms, amplitude 0 to
// 64 before the system game volume scales it.
typedef struct Tone {
	uint16_t freq;
	uint8_t ms, amp;
} Tone;

// One recipe a sound: a higher priority cuts off a lower one playing.
// Unused steps have a length of 0. Tune the sounds here.
typedef struct Recipe {
	uint8_t priority;
	Tone step[kSteps];
} Recipe;

static const Recipe kRecipe[FX_COUNT] = {
	/* FX_NONE */          { 0, { { 0, 0, 0 } } },
	/* FX_SHOOT_SELF */    { 6, { { 880, 20, 48 }, { 440, 20, 40 } } },
	/* FX_SHOOT_NEAR */    { 4, { { 660, 20, 32 }, { 330, 15, 24 } } },
	/* FX_SHOOT_FAR */     { 1, { { 440, 20, 12 } } },
	/* FX_TREE_NEAR */     { 4, { { 300, 30, 32 }, { 200, 30, 24 } } },
	/* FX_TREE_FAR */      { 1, { { 250, 30, 12 } } },
	/* FX_BUILDING_NEAR */ { 5, { { 180, 40, 40 }, { 120, 30, 32 } } },
	/* FX_BUILDING_FAR */  { 2, { { 150, 30, 14 } } },
	/* FX_HIT_SELF */      { 10, { { 120, 60, 64 }, { 90, 60, 64 } } },
	/* FX_HIT_NEAR */      { 7, { { 200, 50, 40 }, { 140, 40, 32 } } },
	/* FX_HIT_FAR */       { 3, { { 160, 40, 14 } } },
	/* FX_BUBBLES */       { 3, { { 1200, 15, 20 }, { 1500, 15, 20 }, { 1100, 15, 20 } } },
	/* FX_SINK_NEAR */     { 10, { { 400, 80, 40 }, { 300, 80, 40 }, { 200, 120, 40 } } },
	/* FX_SINK_FAR */      { 2, { { 300, 100, 14 } } },
	/* FX_BIG_NEAR */      { 9, { { 80, 80, 64 }, { 60, 120, 64 }, { 50, 150, 48 } } },
	/* FX_BIG_FAR */       { 5, { { 70, 120, 20 } } },
	/* FX_MINE_NEAR */     { 8, { { 100, 60, 56 }, { 70, 100, 48 } } },
	/* FX_MINE_FAR */      { 4, { { 90, 80, 18 } } },
	/* FX_LAY_MINE */      { 4, { { 1000, 15, 24 }, { 700, 15, 24 } } },
	/* FX_FARM_NEAR */     { 3, { { 500, 20, 24 }, { 400, 20, 24 } } },
	/* FX_FARM_FAR */      { 1, { { 450, 20, 10 } } },
	/* FX_BUILD_NEAR */    { 3, { { 600, 15, 24 }, { 0, 20, 0 }, { 600, 15, 24 } } },
	/* FX_BUILD_FAR */     { 1, { { 600, 15, 10 } } },
	/* FX_DIE_NEAR */      { 7, { { 900, 40, 32 }, { 600, 40, 32 }, { 400, 60, 32 } } },
	/* FX_DIE_FAR */       { 2, { { 600, 50, 12 } } },
	/* FX_CAPTURE */       { 7, { { 523, 60, 40 }, { 659, 60, 40 }, { 784, 100, 40 } } }
};

// The near and far sound of each kind of event (game.h SND_*). Bubbles and
// laying a mine have no far sound in WinBolo.
static const uint8_t kNear[SND_KINDS] = {
	FX_SHOOT_NEAR, FX_TREE_NEAR, FX_BUILDING_NEAR, FX_HIT_NEAR, FX_BUBBLES,
	FX_SINK_NEAR, FX_BIG_NEAR, FX_MINE_NEAR, FX_LAY_MINE, FX_FARM_NEAR,
	FX_BUILD_NEAR, FX_DIE_NEAR, FX_CAPTURE
};
static const uint8_t kFar[SND_KINDS] = {
	FX_SHOOT_FAR, FX_TREE_FAR, FX_BUILDING_FAR, FX_HIT_FAR, FX_NONE,
	FX_SINK_FAR, FX_BIG_FAR, FX_MINE_FAR, FX_NONE, FX_FARM_FAR,
	FX_BUILD_FAR, FX_DIE_FAR, FX_CAPTURE
};

// The sound an event makes for the viewer (a player), by its distance from
// the viewer's tank at vx, vy, or FX_NONE.
static uint8_t FX_SECTION Effect(const GameSound *e, uint8_t viewer, uint8_t vx, uint8_t vy)
{
	uint8_t gx = e->x > vx ? e->x - vx : vx - e->x;
	uint8_t gy = e->y > vy ? e->y - vy : vy - e->y;
	uint8_t self = e->player == viewer;

	// A hit on our tank is heard at any range, our own shot always.
	if (e->kind == SND_HIT_TANK && self)
		return FX_HIT_SELF;
	if (e->kind == SND_SHOOT && self)
		return FX_SHOOT_SELF;
	// Bubbles and sinking are only for the tank they happen to, near or far
	// by distance, as in WinBolo (tankexp.c, client_snapshot.c).
	if ((e->kind == SND_BUBBLES || e->kind == SND_TANK_SINK) && !self)
		return FX_NONE;
	if (gx >= kNoneRange || gy >= kNoneRange)
		return FX_NONE;
	if (gx <= kSoftRange && gy <= kSoftRange)
		return kNear[e->kind];
	return kFar[e->kind];
}
