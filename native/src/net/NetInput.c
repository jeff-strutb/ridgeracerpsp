/* NetInput.c: the controls of a race between machines: whose are certain up to where, what is guessed beyond, where
 * the race is now, and the host's cars for a guest whose own went astray. */
#include <stdlib.h>

#include "net_int.h"
#include "rr/rr_math.h"

enum {
    /* A guest's controls that are this late are not waited for any more: the host makes do with what was held, and
       that is what counts. A third of a second is more than any network in a house needs. */
    LATE = 20,
    MOST_INPUTS = 90,           /* of a player in one packet */
    INPUT_BYTES = 3,
    PIECE = 1200, MOST_PIECES = 128,
    PIECES_A_TICK = 4,
    STATE_MS = 6000,            /* the longest one is on its way: a guest takes none that is 8 seconds old */
    HASHES = 16
};

static uint32_t s_in[NET_PLAYERS][NET_INPUTS];  /* certain */
static int s_have[NET_PLAYERS];                 /* before this tick */
static uint32_t s_own[NET_INPUTS];              /* what this machine's player did */
static int s_made;
static uint32_t s_presses;                      /* that no tick has had yet */
static int s_peerHas[NET_PLAYERS][NET_PLAYERS]; /* the host's: [guest][player]; a guest's own: [0][itself] */
static int s_tick;                              /* the host's race is here */
static int s_sent;                              /* everything new has gone out since the last step */

static double s_offset[NET_SAMPLES];            /* the host's ticks, in milliseconds, less this machine's clock */
static int s_offsets;

typedef struct Hash {
    int tick;
    uint32_t hash;
} Hash;
static Hash s_hash[HASHES], s_newest;

/* The state on its way. The host's: the one it gives; a guest's: the one that is coming in. */
static uint8_t *s_state;
static int s_stateRoom, s_stateSize, s_stateTick, s_stateReady;
static int s_stateNext[NET_PLAYERS];            /* the host's: how many pieces each guest was sent */
static double s_stateSince, s_stateBegan;
static uint8_t s_piece[MOST_PIECES];
static int s_ask;                               /* a guest's */
static int s_takenTick;                         /* of the state it took last */
static int s_asked[NET_PLAYERS];                /* the host's */

void net_race_reset(void)
{
    memset(s_in, 0, sizeof s_in);
    memset(s_have, 0, sizeof s_have);
    memset(s_own, 0, sizeof s_own);
    memset(s_peerHas, 0, sizeof s_peerHas);
    memset(s_asked, 0, sizeof s_asked);
    for (int i = 0; i < HASHES; i++)
        s_hash[i].tick = -1;
    s_newest = (Hash){ -1, 0 };
    s_made = s_tick = s_offsets = 0;
    s_presses = 0;
    s_ask = s_stateReady = s_stateSize = s_sent = 0;
    s_stateTick = s_takenTick = -1;
    s_stateSince = -1e9;
}

void net_race_free(void)
{
    free(s_state);
    s_state = NULL;
    s_stateRoom = 0;
    net_race_reset();
}

/* ---- the controls ---- */
/* What a player is taken to do after the last certain tick: go on as before. */
static uint32_t guess(int player)
{
    int have = s_have[player];

    return have > 0 ? s_in[player][(have - 1) % NET_INPUTS] & ~(uint32_t)NET_PRESSES : 0;
}

static void append(int player, uint32_t input)
{
    s_in[player][s_have[player]++ % NET_INPUTS] = input & NET_INPUT;
}

void NetInput_Put(int tick, uint32_t input)
{
    int until = tick + NetSession_Me()->delay;

    input |= s_presses;
    s_presses = input & NET_PRESSES;
    for (; s_made <= until; s_made++) {
        s_own[s_made % NET_INPUTS] = input;
        if (g_net.host)
            append(0, input);
        input &= ~(uint32_t)NET_PRESSES;
        s_presses = 0;
    }
}

uint32_t NetInput_Get(int player, int tick)
{
    if (tick < s_have[player])
        return s_in[player][tick % NET_INPUTS];
    if (player == g_net.me && tick < s_made)
        return s_own[tick % NET_INPUTS];
    return guess(player);
}

int NetInput_Certain(void)
{
    int least = s_have[0];

    for (int i = 1; i < NET_PLAYERS; i++)
        if (s_have[i] < least)
            least = s_have[i];
    return least;
}

/* ---- the clock ---- */
double NetRace_Now(void)
{
    double best;
    int n = s_offsets < NET_SAMPLES ? s_offsets : NET_SAMPLES;

    if (g_net.host)
        return s_tick;
    if (!n)
        return -1.0;
    /* A packet that was held up on its way makes the host look late: the one that says most is nearest. */
    best = s_offset[0];
    for (int i = 1; i < n; i++)
        if (s_offset[i] > best)
            best = s_offset[i];
    return (best + os_net_ms()) / NET_TICK_MS;
}

static void hear_tick(int tick)
{
    float rtt = net_rtt_least(&g_netPeer[0]);

    s_offset[s_offsets++ % NET_SAMPLES] = tick * NET_TICK_MS + (rtt > 0.0f ? rtt * 0.5 : 0.0) - os_net_ms();
}

void NetRace_SetTick(int tick) { s_tick = tick; }

/* ---- the same race everywhere ---- */
void NetRace_SetHash(int tick, uint32_t hash) { s_newest = (Hash){ tick, hash }; }

int NetRace_HostHash(int tick, uint32_t *hash)
{
    for (int i = 0; i < HASHES; i++)
        if (s_hash[i].tick == tick) {
            *hash = s_hash[i].hash;
            return 1;
        }
    return 0;
}

static void keep_hash(int tick, uint32_t hash)
{
    if (tick < 0 || tick == s_newest.tick)
        return;
    memmove(s_hash + 1, s_hash, sizeof s_hash - sizeof s_hash[0]);
    s_hash[0] = s_newest = (Hash){ tick, hash };
}

static int pieces(int size) { return (size + PIECE - 1) / PIECE; }

static int state_room(int size)
{
    if (size > s_stateRoom) {
        uint8_t *p = realloc(s_state, (size_t)size);
        if (!p)
            return 0;
        s_state = p;
        s_stateRoom = size;
    }
    return 1;
}

void NetRace_AskState(void) { s_ask = 1; }

int NetRace_StateAsked(void)
{
    int asked = 0;

    for (int i = 1; i < NET_PLAYERS; i++)
        asked |= g_net.lobby.player[i].present && s_asked[i];
    /* Once all of it has gone out it has a second to arrive. */
    return g_net.host && asked && os_net_ms() - s_stateSince > 1000.0;
}

void NetRace_GiveState(int tick, const void *state, int size)
{
    if (pieces(size) > MOST_PIECES || !state_room(size))
        return;
    memcpy(s_state, state, (size_t)size);
    s_stateSize = size;
    s_stateTick = tick;
    memset(s_stateNext, 0, sizeof s_stateNext);
    s_stateSince = s_stateBegan = os_net_ms();
}

int NetRace_TakeState(const void **state, int *size)
{
    if (!s_stateReady)
        return -1;
    s_stateReady = 0;
    s_takenTick = s_stateTick;
    *state = s_state;
    *size = s_stateSize;
    return s_stateTick;
}

static void take_piece(Wire *w)
{
    int tick = (int)wire_get(w, 4), size = (int)wire_get(w, 4), i = (int)wire_get(w, 1), n;
    const uint8_t *p;

    if (w->bad || !s_ask || size <= 0 || size > PIECE * MOST_PIECES || i >= pieces(size) || tick < s_stateTick
        || tick <= s_takenTick)
        return;
    if (tick > s_stateTick || size != s_stateSize) {
        if (!state_room(size))
            return;
        memset(s_piece, 0, sizeof s_piece);
        s_stateTick = tick;
        s_stateSize = size;
    }
    n = rr_clampi(size - i * PIECE, 0, PIECE);
    p = wire_take(w, n);
    if (!p)
        return;
    memcpy(s_state + i * PIECE, p, (size_t)n);
    s_piece[i] = 1;
    for (int k = 0; k < pieces(size); k++)
        if (!s_piece[k])
            return;
    s_stateReady = 1;
    s_ask = 0;
}

/* Each guest gets the pieces in turn, as fast as its link takes them: over Bluetooth that is two or three seconds. */
static void send_pieces(void)
{
    int n = pieces(s_stateSize), under_way = 0;
    double now = os_net_ms();

    if (!n)
        return;
    for (int g = 1; g < NET_PLAYERS; g++) {
        if (!g_net.lobby.player[g].present || !s_asked[g])
            continue;
        for (int k = 0; k < PIECES_A_TICK; k++) {
            int i = s_stateNext[g] % n;
            Wire w = net_begin(PK_STATE, &g_netPeer[g]);

            wire_put(&w, g_net.lobby.race, 1);
            wire_put(&w, (uint32_t)s_stateTick, 4);
            wire_put(&w, (uint32_t)s_stateSize, 4);
            wire_put(&w, (uint32_t)i, 1);
            wire_bytes(&w, s_state + i * PIECE, rr_clampi(s_stateSize - i * PIECE, 0, PIECE));
            if (net_end(&w, &g_netPeer[g]) != 0)
                break;                  /* the same one next time */
            s_stateNext[g]++;
        }
        under_way |= s_stateNext[g] < n;
    }
    if (under_way && now - s_stateBegan < STATE_MS)
        s_stateSince = now;
}

/* ---- the packets ---- */
/* The controls of a player from a tick on, as many as there are and fit. */
static void put_inputs(Wire *w, const uint32_t *ring, int first, int until)
{
    int n = rr_clampi(until - first, 0, MOST_INPUTS);

    wire_put(w, (uint32_t)first, 4);
    wire_put(w, (uint32_t)n, 1);
    for (int i = 0; i < n; i++)
        wire_put(w, ring[(first + i) % NET_INPUTS], INPUT_BYTES);
}

/* Takes those that come next, and passes over those that are known. */
static void get_inputs(Wire *w, int player)
{
    int first = (int)wire_get(w, 4), n = (int)wire_get(w, 1);

    for (int i = 0; i < n; i++) {
        uint32_t input = wire_get(w, INPUT_BYTES);
        if (!w->bad && first + i == s_have[player])
            append(player, input);
    }
}

static void send_input(void)
{
    Wire w = net_begin(PK_INPUT, &g_netPeer[0]);

    wire_put(&w, g_net.lobby.race, 1);
    for (int i = 0; i < NET_PLAYERS; i++)
        wire_put(&w, (uint32_t)s_have[i], 4);
    wire_put(&w, (uint32_t)s_ask, 1);
    put_inputs(&w, s_own, s_peerHas[0][g_net.me], s_made);
    net_end(&w, &g_netPeer[0]);
}

static void send_inputs(int guest)
{
    Wire w = net_begin(PK_INPUTS, &g_netPeer[guest]);

    wire_put(&w, g_net.lobby.race, 1);
    wire_put(&w, (uint32_t)s_tick, 4);
    wire_put(&w, (uint32_t)s_have[guest], 4);
    wire_put(&w, (uint32_t)s_newest.tick, 4);
    wire_put(&w, s_newest.hash, 4);
    for (int i = 0; i < NET_PLAYERS; i++)
        put_inputs(&w, s_in[i], s_peerHas[guest][i], s_have[i]);
    net_end(&w, &g_netPeer[guest]);
}

void net_race_packet(int type, Wire *w, int player)
{
    int race = (int)wire_get(w, 1);

    if (w->bad || race != g_net.lobby.race || g_net.lobby.phase == NET_PHASE_LOBBY)
        return;
    if (type == PK_INPUT && g_net.host) {
        for (int i = 0; i < NET_PLAYERS; i++) {
            int has = (int)wire_get(w, 4);
            if (!w->bad && has > s_peerHas[player][i] && has <= s_have[i])
                s_peerHas[player][i] = has;
        }
        s_asked[player] = (int)wire_get(w, 1);
        get_inputs(w, player);
    } else if (type == PK_INPUTS && !g_net.host) {
        int tick = (int)wire_get(w, 4), has = (int)wire_get(w, 4), at = (int)wire_get(w, 4);
        uint32_t hash = wire_get(w, 4);

        if (w->bad || tick < 0)
            return;
        /* (the race goes on for the host before the lobby says so here) */
        g_net.lobby.phase = NET_PHASE_RACE;
        hear_tick(tick);
        if (has > s_peerHas[0][g_net.me] && has <= s_made)
            s_peerHas[0][g_net.me] = has;
        keep_hash(at, hash);
        for (int i = 0; i < NET_PLAYERS; i++)
            get_inputs(w, i);
        /* The host did not wait for some of this player's: they are past. */
        if (s_peerHas[0][g_net.me] < s_have[g_net.me])
            s_peerHas[0][g_net.me] = s_have[g_net.me] < s_made ? s_have[g_net.me] : s_made;
    } else if (type == PK_STATE && !g_net.host) {
        take_piece(w);
    }
}

static void send_race(void)
{
    if (!g_net.host) {
        if (s_offsets)
            send_input();
        return;
    }
    for (int i = 1; i < NET_PLAYERS; i++) {
        if (!g_net.lobby.player[i].present) {
            while (s_have[i] < s_have[0] || s_have[i] <= s_tick)
                append(i, NET_GONE);
            continue;
        }
        while (s_have[i] < s_tick - LATE)
            append(i, guess(i));
    }
    for (int i = 1; i < NET_PLAYERS; i++)
        if (g_net.lobby.player[i].present)
            send_inputs(i);
    send_pieces();
}

void NetRace_Send(void)
{
    send_race();
    s_sent = 1;
}

void net_race_step(void)
{
    if (!s_sent)
        send_race();
    s_sent = 0;
}
