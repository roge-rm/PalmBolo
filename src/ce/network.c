// Windows CE uses the Palm UDP frames, map transfer and turn clock.
#include "network.h"
#include "../net/udpwire.h"
#include "../net/netutil.h"
#include "../net/lockstep.h"
#include "../game/util.h"

#ifndef CE_NETWORK_TEST
#include <windows.h>
#include <winsock.h>

#ifdef SH3
// Windows CE 2.0 has no WSAStartup or WSACleanup.
#define OpenLibrary() 1
#define CloseLibrary() ((void)0)
#else
static int started;
static int OpenLibrary(void)
{
	WSADATA data;
	started = WSAStartup(MAKEWORD(1, 1), &data) == 0;
	return started;
}

static void CloseLibrary(void)
{
	if (started) WSACleanup();
	started = 0;
}
#endif
#define ws_socket socket
#define ws_closesocket closesocket
#define ws_bind bind
#define ws_ioctlsocket ioctlsocket
#define ws_recvfrom recvfrom
#define ws_sendto sendto
typedef int AddrLen;
#endif

static SOCKET fd = INVALID_SOCKET;
static Lockstep ls;
static UdpWire wire;
static GameState *game;
static int phase, budget, finished;
static uint32_t serial, opened;
static const char *reason;
static uint8_t bytes[65535];
static uint16_t length;
static GameSetup settings;

static int SendPacket(UdpAddress dest, const uint8_t *packet, uint8_t n)
{
	struct sockaddr_in a;
	net_zero(&a, sizeof(a));
	a.sin_family = AF_INET;
	net_put16((uint8_t *)&a.sin_port, dest.port);
	net_put32((uint8_t *)&a.sin_addr, dest.ip);
	return ws_sendto(fd, (const char *)packet, n, 0, (struct sockaddr *)&a, sizeof(a)) != n;
}

int link_send(Link *l, uint8_t to, const uint8_t *data, uint8_t len)
{
	UdpAddress dest;
	uint8_t packet[UDP_PACKET], n;
	(void)l;
	n = udp_wire_send(&wire, to, data, len, &dest, packet);
	return !n || SendPacket(dest, packet, n);
}

uint8_t link_recv(Link *l, uint8_t *from, uint8_t *buf)
{
	uint8_t packet[UDP_PACKET+1], reply[UDP_PACKET], replyLen, n;
	struct sockaddr_in a;
	UdpAddress addr;
	(void)l;
	while (budget > 0) {
		AddrLen size = sizeof(a);
		int count = ws_recvfrom(fd, (char *)packet, sizeof(packet), 0, (struct sockaddr *)&a, &size);
		budget--;
		if (count < 0) break;
		if (size < sizeof(a) || a.sin_family != AF_INET || count > UDP_PACKET) continue;
		addr.ip = net_get32((uint8_t *)&a.sin_addr);
		addr.port = net_get16((uint8_t *)&a.sin_port);
		n = udp_wire_recv(&wire, addr, packet, (uint16_t)count, from, buf, reply, &replyLen);
		if (replyLen) SendPacket(addr, reply, replyLen);
		if (n) return n;
	}
	return 0;
}

void NetEnd(void)
{
	if (fd != INVALID_SOCKET) {
		int i;
		ls_leave(&ls);
		for (i = 0; i < 3 && ls.stopLeft; i++) ls_poll(&ls, GetTickCount());
		ws_closesocket(fd);
		fd = INVALID_SOCKET;
	}
	CloseLibrary();
	phase = NET_OFF;
}

static int StopGame(const char *why)
{
	NetEnd();
	reason = why;
	phase = NET_STOPPED;
	return 0;
}

static void GetMap(void *ctx, uint16_t off, uint8_t *dst, uint8_t n)
{
	(void)ctx;
	net_copy(dst, bytes + off, n);
}

static uint8_t PutMap(void *ctx, uint16_t off, const uint8_t *src, uint8_t n)
{
	(void)ctx;
	if ((uint32_t)off + n > ls.start.mapLen) return 1;
	net_copy(bytes + off, src, n);
	return 0;
}

static int OpenGame(GameState *g, const char *ip)
{
	struct sockaddr_in a;
	UdpAddress remote;
	Link l;
	u_long on = 1;
	NetEnd();
	finished = 0;
	net_zero(&ls, sizeof(ls));
	remote.ip = 0;
	remote.port = UDP_PORT;
	if (ip && !udp_ip(ip, &remote.ip)) return StopGame("Invalid host address");
	if (!OpenLibrary()) return StopGame("Winsock unavailable");
	fd = ws_socket(AF_INET, SOCK_DGRAM, 0);
	if (fd == INVALID_SOCKET || ws_ioctlsocket(fd, FIONBIO, &on))
		return StopGame("Cannot open UDP socket");
	net_zero(&a, sizeof(a));
	a.sin_family = AF_INET;
	if (!ip) net_put16((uint8_t *)&a.sin_port, UDP_PORT);
	if (ws_bind(fd, (struct sockaddr *)&a, sizeof(a)))
		return StopGame("Cannot bind UDP socket");
	opened = GetTickCount();
	udp_wire_open(&wire, !ip, opened ^ (++serial * 0x9e3779b9U), remote);
	net_zero(&l, sizeof(l));
	l.kind = LINK_UDP;
	if (ip) {
		l.node = 1;
		ls_join_open(&ls, &l, "Guest");
	} else ls_host_open(&ls, &l, "Host");
	game = g;
	phase = NET_LOBBY;
	return 1;
}

int NetHost(GameState *g, const uint8_t *map, uint16_t len, const GameSetup *options, int teams, const char *name)
{
	if (!OpenGame(g, NULL)) return 0;
	net_copy(bytes, map, len);
	length = len;
	settings = *options;
	ls_host_lobby(&ls, name, settings.numBots, (uint8_t)teams, GetMap, NULL);
	return 1;
}

int NetJoin(GameState *g, const char *ip)
{
	return OpenGame(g, ip);
}

int NetPlayers(void)
{
	int count = 0;
	uint8_t mask = ls.seated;
	// A joiner can receive START without seeing the lobby.
	if (ls.gotStart) return ls.start.numPlayers;
	for (; mask; mask >>= 1) count += mask & 1;
	return count;
}

int NetBots(void)
{
	int freeSlots = LS_SLOTS - NetPlayers();
	int bots = ls.gotStart ? ls.start.numBots : ls.lobbyBots;
	return bots > freeSlots ? freeSlots : bots;
}

const char *NetName(int slot)
{
	return slot >= 0 && slot < NetPlayers() ? ls.start.names[slot] : "";
}

int NetMapPercent(int slot)
{
	uint32_t have;
	if (phase != NET_STARTING || !ls.start.mapLen || slot <= 0 || slot >= NetPlayers()) return -1;
	if (ls.host && (ls.fetching & (1 << slot))) have = ls.mapAck[slot];
	else if (!ls.host && slot == ls.slot && ls.fetch == LS_MAP_GETTING) have = ls.mapHave;
	else return -1;
	return (int)(have * 100 / ls.start.mapLen);
}

const char *NetMapName(void) { return ls.mapName; }
int NetTeams(void) { return ls.lobbyTeams || (ls.gotStart && ls.start.allies[0]); }
int NetCanStart(void) { return phase == NET_LOBBY && ls.host && NetPlayers() > 1; }
int NetIsHost(void) { return ls.host; }
int NetSlot(void) { return ls.slot; }

static int LoadMap(uint16_t len)
{
	MapSource src;
	MapMemory mem;
	int err;
	map_source_memory(&src, &mem, bytes, len);
	err = map_parse(&game->map, &src);
	if (err != MAP_OK) return StopGame(map_error_text(err));
	if (ls.host && !game->map.numStarts) return StopGame("Map has no start");
	return 1;
}

static void BeginPlay(void)
{
	GameSetup setup;
	ls_setup(&ls.start, &setup);
	game_set_viewer(ls.slot);
	game_init(game, ls.start.seed, &setup);
}

int NetStart(void)
{
	LsStart st;
	int n, half, i, j;
	if (!NetCanStart()) return 0;
	if (!LoadMap(length)) return 0;
	net_zero(&st, sizeof(st));
	st.seed = GetTickCount() ^ wire.session;
	st.mapSum = ~util_crc(0xffffffffU, bytes, length);
	st.mapLen = length;
	st.numBots = (uint8_t)NetBots();
	st.botLevel = settings.botLevel;
	st.hiddenMines = settings.hiddenMines;
	st.timeLimit = settings.timeLimit;
	st.gameType = settings.gameType;
	n = NetPlayers() + st.numBots;
	half = (n + 1) / 2;
	if (ls.lobbyTeams)
		for (i = 0; i < n; i++)
			for (j = 0; j < n; j++)
				if (i != j && (i < half) == (j < half)) st.allies[i] |= 1 << j;
	st.delay = ls_delay_for(ls_rtt(&ls));
	ls_host_start(&ls, &st);
	BeginPlay();
	phase = NET_STARTING;
	return 1;
}

static void SyncPeers(void)
{
	uint8_t nodes = 0;
	int i;
	for (i = 1; i < LS_SLOTS; i++)
		if (ls.seated & (1 << i)) nodes |= 1 << ls.node[i];
	udp_wire_sync(&wire, ls.host && ls.state == LS_LOBBY, nodes);
}

static const char *Desync(void)
{
	static char message[32] = "Out of sync at tick ";
	char *p = message + sizeof("Out of sync at tick ") - 1;
	uint32_t n = ls.badTick, place = 1;
	while (place <= n / 10) place *= 10;
	do {
		*p++ = (char)('0' + n / place);
		n %= place;
		place /= 10;
	} while (place);
	*p = 0;
	return message;
}

int NetPoll(void)
{
	uint32_t now = GetTickCount();
	if (phase == NET_OFF || phase == NET_STOPPED) return phase;
	SyncPeers();
	budget = 32;
	ls_poll(&ls, now);
	SyncPeers();
	if (ls.state == LS_STOPPED) {
		switch (ls.stop) {
		case LS_STOP_DESYNC: StopGame(Desync()); break;
		case LS_STOP_VERSION: StopGame("Different game version"); break;
		case LS_STOP_FULL: StopGame("Game full or started"); break;
		case LS_STOP_MAP: StopGame("Map transfer failed"); break;
		case LS_STOP_DROPPED: StopGame("Bot took over your tank"); break;
		case LS_STOP_HOST_LOST: StopGame("Host stopped responding"); break;
		case LS_STOP_HOST_LEFT: StopGame("Host left"); break;
		default: StopGame("Connection closed"); break;
		}
	} else if (ls.state == LS_HELLO && !ls.inLobby && now - opened >= 10000) {
		StopGame("No host reply");
	} else if (!ls.host && ls.state == LS_STARTING) {
		phase = NET_STARTING;
		if (ls.fetch == LS_MAP_NONE) ls_join_fetch(&ls, PutMap, NULL);
		if (ls.fetch == LS_MAP_GOT && LoadMap(ls.start.mapLen)) {
			BeginPlay();
			ls_join_ready(&ls);
			phase = NET_PLAY;
		}
	} else if (ls.state == LS_PLAYING) {
		phase = NET_PLAY;
		if (ls.finishing && ls_finished(&ls)) {
			finished = 1;
			StopGame("Game over");
		}
	}
	return phase;
}

int NetReady(void) { return phase == NET_PLAY && !game->over && ls_ready(&ls); }
int NetFinished(void) { return finished; }
void NetTick(const GameInput *in)
{
	ls_tick(&ls, game, in);
	if (game->over) ls_finish(&ls, game);
}

const char *NetStatus(void)
{
	switch (phase) {
	case NET_LOBBY:
		if (ls.host) return NetCanStart() ? "Ready to start" : "Waiting for players";
		return ls.inLobby || ls.gotStart ? "Waiting for host" : "Looking for host";
	case NET_STARTING: return ls.host ? "Waiting for players" : "Receiving map";
	case NET_PLAY: return ls_waiting(&ls) ? "Waiting for players" : "";
	case NET_STOPPED: return reason;
	default: return "";
	}
}
