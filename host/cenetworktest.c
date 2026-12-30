// Play both sides of the CE adapter against the Palm-compatible UDP
// fixture, with its packet loss and backpressure. Use ephemeral ports.
#define main udp_test_main
#define link_send peer_send
#define link_recv peer_recv
#include "udptest.c"
#undef main
#undef link_send
#undef link_recv

#include <sys/ioctl.h>
#define CE_NETWORK_TEST
#define SOCKET int
#define INVALID_SOCKET (-1)
#define ws_closesocket close
#define ws_socket socket
#define ws_sendto sendto
#define ws_recvfrom recvfrom
#define ws_ioctlsocket ioctl
#define OpenLibrary() 1
#define CloseLibrary() ((void)0)
typedef socklen_t AddrLen;
static uint32_t clockMs;
#define GetTickCount() clockMs

static int ws_bind(int sock, struct sockaddr *address, int len)
{
	struct sockaddr_in *a = (struct sockaddr_in *)address;
	assert(!a->sin_port || ntohs(a->sin_port) == UDP_PORT);
	a->sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	a->sin_port = 0;
	return bind(sock, address, len);
}
#define link_send ce_send
#define link_recv ce_recv
#include "../src/ce/network.c"
#undef link_send
#undef link_recv

enum { LAST_TURN = 270, LIMIT = LAST_TURN * LS_TICKS + 1 };
static int delayFinal;
enum { GAP = (65535 / LS_CHUNK - 1) * LS_CHUNK };
static int gapDropped, gapRequested, gapRetried;
int link_send(Link *l, uint8_t to, const uint8_t *b, uint8_t len)
{
	// Drop the penultimate chunk. The joiner has the short last chunk
	// when it asks the host to fill the gap.
	if (sourceLen == 65535 && len >= 4) {
		if (l == &ls.link && b[0] == 17) {
			uint16_t off = net_get16(b + 1);
			assert(off % LS_CHUNK == 0);
			if (off == GAP) {
				gapDropped = 1;
				if (!gapRequested) return 0;
				gapRetried = 1;
			}
		}
		if (l != &ls.link && b[0] == 16 && net_get16(b + 1) == GAP && b[3])
			gapRequested = 1;
	}
	// Hold back the final turn until the host reaches its own results.
	if (delayFinal && l == &ls.link && len >= 6 && b[0] == 6 &&
	    net_get16(b+3) + (b[5] & 63) > LAST_TURN) return 0;
	return (l == &ls.link ? ce_send : peer_send)(l, to, b, len);
}
uint8_t link_recv(Link *l, uint8_t *from, uint8_t *b)
{
	return (l == &ls.link ? ce_recv : peer_recv)(l, from, b);
}

enum { LEAVE, TIMED, BAD_MAP, DESYNC, HOST_LEFT, HOST_LOST, BUSY };

static void match(int ceHost, int scenario)
{
	static GameState ce;
	Dev *peer = &dev[ceHost];
	int bots = scenario == BUSY ? 6 : 2;
	int progress = 0;
	memset(&ce, 0, sizeof(ce));
	clockMs = 0;
	mapstore_host_bank(!ceHost);
	mapstore_open(TERRAIN_DEEP_SEA);
	if (ceHost) {
		struct sockaddr_in a;
		socklen_t size = sizeof(a);
		GameSetup settings = {0};
		settings.numBots = scenario == BUSY ? 7 : bots;
		settings.botLevel = BOT_HARD;
		settings.hiddenMines = 1;
		settings.timeLimit = 5;
		assert(NetHost(&ce, source, sourceLen, &settings, 1, "Everard Island"));
		assert(!strcmp(NetStatus(), "Waiting for players"));
		assert(NetPlayers() == 1 && NetBots() == settings.numBots && NetTeams());
		assert(!getsockname(fd, (struct sockaddr *)&a, &size));
		dev[0].address = endpoint(a);
		open_dev(1);
		ls_join_open(&peer->ls, &peer->link, "Palm");
	} else {
		open_dev(0);
		ls_host_open(&peer->ls, &peer->link, "Palm");
		ls_host_lobby(&peer->ls, "Everard Island", bots, 0, get_map, NULL);
		assert(NetJoin(&ce, "127.0.0.1"));
		assert(!strcmp(NetStatus(), "Looking for host"));
		assert(!NetPlayers() && !NetBots() && !NetMapName()[0]);
		assert(wire.peers[0].address.ip == peer->address.ip);
		wire.peers[0].address.port = peer->address.port;
	}
	for (; clockMs < 45000; clockMs += 10) {
		GameInput input = {0};
		mapstore_host_bank(!ceHost);
		game_set_viewer(!ceHost);
		if (NetPoll() == NET_STOPPED) {
			assert(!NetFinished());
			if (scenario == BAD_MAP) assert(!strcmp(NetStatus(), "Map transfer failed"));
			else if (scenario == HOST_LEFT) assert(!strcmp(NetStatus(), "Host left"));
			else if (scenario == HOST_LOST) assert(!strcmp(NetStatus(), "Host stopped responding"));
			else {
				assert(scenario == DESYNC && ls.badTick == 256);
				assert(!strcmp(NetStatus(), "Out of sync at tick 256"));
			}
			printf("CE join: %s\n", NetStatus());
			close(peer->socket);
			return;
		}
		if (NetCanStart()) {
			assert(!strcmp(NetStatus(), "Ready to start"));
			assert(NetPlayers() == 2 && NetBots() == bots && !strcmp(NetName(1), "Palm"));
			assert(NetStart());
		}
		assert(NetMapPercent(0) == -1 && NetMapPercent(2) == -1);
		if (NetMapPercent(1) > 0) {
			assert(phase == NET_STARTING && NetMapPercent(1) <= 100);
			progress = 1;
		}
		if (ce.tick < 1024 && NetReady()) {
			input.keys = ce.tick % 40 < 20 ? IN_FASTER | IN_RIGHT : IN_FIRE;
			NetTick(&input);
		}
		mapstore_host_bank(ceHost);
		game_set_viewer(ceHost);
		if (scenario == HOST_LOST && peer->game.tick >= 64) continue;
		ls_poll(&peer->ls, clockMs);
		if (!ceHost) {
			sync_host();
			if (peer->ls.state == LS_LOBBY && peer->ls.seated == 3) {
				LsStart start = {0};
				start.seed = 42;
				start.mapLen = sourceLen;
				start.mapSum = ~util_crc(0xffffffffU, source, sourceLen);
				if (scenario == BAD_MAP) start.mapSum ^= 1;
				start.delay = scenario == BUSY ? 1 : 3;
				start.numBots = bots;
				start.botLevel = BOT_NORMAL;
				start.hiddenMines = 1;
				ls_host_start(&peer->ls, &start);
				setup(0);
			}
		} else if (!peer->ready && peer->ls.state == LS_STARTING) {
			if (peer->ls.fetch == LS_MAP_NONE) ls_join_fetch(&peer->ls, put_map, peer);
			if (peer->ls.fetch == LS_MAP_GOT) {
				assert(!memcmp(peer->map, source, sourceLen));
				setup(1);
				ls_join_ready(&peer->ls);
			}
		}
		if (peer->ready && peer->game.tick < 1024 && ls_ready(&peer->ls)) {
			input.keys = peer->game.tick % 50 < 20 ? IN_FASTER | IN_LEFT : IN_FIRE;
			ls_tick(&peer->ls, &peer->game, &input);
			if (peer->game.tick == 64) {
				if (scenario == DESYNC) peer->game.tanks[0].kills++;
				if (scenario == HOST_LEFT) ls_leave(&peer->ls);
			}
		}
		if (peer->game.tick == 1024 && ce.tick == 1024) break;
	}
	assert(scenario == TIMED || scenario == LEAVE || scenario == BUSY);
	assert(clockMs < 45000 && NetSlot() == !ceHost && ce.numTanks == bots + 2);
	assert(progress && NetMapPercent(1) == -1);
	assert(NetPlayers() == 2 && NetBots() == bots && NetTeams() == ceHost);
	assert(!strcmp(NetMapName(), "Everard Island") && !NetName(2)[0]);
	assert(!strcmp(NetName(NetSlot()), ceHost ? "Host" : "Guest"));
	assert(ls.sumsCompared && peer->ls.sumsCompared);
	assert(game_checksum(&ce) == game_checksum(&peer->game));
	uint32_t terrain = game_terrain_checksum();
	mapstore_host_bank(!ceHost);
	assert(terrain == game_terrain_checksum());
	assert(!(ce.botMask & 3));
	if (scenario == TIMED) {
		uint32_t endedAt = 0;
		GameInput input = {0};
		ce.timeLimit = peer->game.timeLimit = LIMIT;
		delayFinal = 1;
		for (int i = 0; i < 500; i++) {
			clockMs += 10;
			mapstore_host_bank(0);
			game_set_viewer(0);
			if (endedAt && clockMs - endedAt >= 250) delayFinal = 0;
			NetPoll();
			if (NetReady()) NetTick(&input);
			if (ce.over && !endedAt) endedAt = clockMs;
			if (endedAt && delayFinal) assert(ls.finishing && phase == NET_PLAY && !peer->game.over);
			mapstore_host_bank(1);
			game_set_viewer(1);
			ls_poll(&peer->ls, clockMs);
			if (!peer->game.over && ls_ready(&peer->ls)) ls_tick(&peer->ls, &peer->game, &input);
			if (peer->game.over) ls_finish(&peer->ls, &peer->game);
			if (phase == NET_STOPPED && peer->ls.ended && peer->game.over) break;
		}
		assert(endedAt && !delayFinal && phase == NET_STOPPED && NetFinished() && peer->ls.ended);
		assert(ce.tick == LIMIT && peer->game.over && game_checksum(&ce) == game_checksum(&peer->game));
		close(peer->socket);
		puts("CE host waited for the delayed final turn");
		return;
	}
	NetEnd();
	assert(!strcmp(NetName(ceHost), "Palm"));
	game_set_viewer(ceHost);
	mapstore_host_bank(ceHost);
	for (int i = 0; i < 500; i++) {
		GameInput input = {0};
		clockMs += 10;
		ls_poll(&peer->ls, clockMs);
		if (ls_ready(&peer->ls)) ls_tick(&peer->ls, &peer->game, &input);
		if (peer->ls.state == LS_STOPPED || (peer->game.botMask & 2)) break;
	}
	if (ceHost) assert(peer->ls.stop == LS_STOP_HOST_LEFT);
	else assert(peer->game.botMask & 2);
	close(peer->socket);
	printf("CE %s: map, %d bots, 1024 ticks and terrain agree\n", ceHost ? "host" : "join", bots);
}

int main(void)
{
	FILE *f = fopen("res/everard.map", "rb");
	assert(f);
	sourceLen = fread(source, 1, sizeof(source), f);
	fclose(f);
	assert(sourceLen);
	match(1, LEAVE);
	match(0, LEAVE);
	match(1, TIMED);
	match(0, BAD_MAP);
	match(0, HOST_LEFT);
	match(0, HOST_LOST);
	match(0, DESYNC);
	match(1, BUSY);
	match(0, BUSY);
	sourceLen = sizeof(source);
	match(1, LEAVE);
	assert(gapDropped && gapRequested && gapRetried);
	puts("CE host recovered a missing chunk at the end of a 65535-byte map");
	return 0;
}
