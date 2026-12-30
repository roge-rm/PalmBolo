#ifndef CE_NETWORK_H
#define CE_NETWORK_H

#include "../game/game.h"

enum { NET_OFF, NET_LOBBY, NET_STARTING, NET_PLAY, NET_STOPPED };

// Host, Join and Start return nonzero on success. Poll during the lobby,
// game and results until NET_STOPPED. NetStatus gives the reason.
int NetHost(GameState *g, const uint8_t *map, uint16_t len, const GameSetup *options, int teams, const char *name);
int NetJoin(GameState *g, const char *ip);
int NetStart(void);
void NetEnd(void);
int NetPoll(void);
int NetReady(void);
int NetFinished(void);
void NetTick(const GameInput *in);
int NetSlot(void);
const char *NetStatus(void);
int NetIsHost(void);
int NetCanStart(void);

// Player slots come first, followed by bots. Names stay available for
// the results until the next Host or Join.
int NetPlayers(void);
int NetBots(void);
int NetTeams(void);
const char *NetName(int slot);
const char *NetMapName(void);
int NetMapPercent(int slot);  // -1 if no transfer is visible for this slot
#endif
