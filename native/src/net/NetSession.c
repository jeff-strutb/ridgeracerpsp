/* NetSession.c: a game on the local network: finding one, joining it, the lobby, and who is still there. */
#include "net/NetSession.h"

#include <stdio.h>
#include <stdlib.h>

#include "net_int.h"
#include "rr/rr_math.h"

enum { MAGIC = 0x5252, VERSION = 1, HEAD = 17 };

#define SILENCE_MS      5000.0          /* after which a machine counts as gone */
#define LOAD_MS         60000.0         /* the longest a race is waited for */
#define END_MS          8000.0          /* and those who have not seen its end */
#define ANNOUNCE_MS     1000.0
#define REPEAT_MS       100.0           /* the lobby, and a guest's part of it */
#define FORGET_MS       4000.0          /* a game that is not heard of any more */
#define QUIET_MS        250.0           /* a way that is silent for so long is not relied on alone */
#define DEAF_MS         2500.0          /* so long counts what the other side says of its hearing */
#define GIVE_UP_MS      3000.0          /* in the lobby a way that is silent for so long is left */
#define SPARE_MS        10000.0         /* so long a guest that has a good way looks for a spare one */

NetSession g_net;
Peer g_netPeer[NET_PLAYERS];

static int (*s_fit)(int car, int carClass);
static uint32_t s_dataId;
static NetPlayer s_own;                 /* this machine's player as the player has it */
static uint8_t s_rules;                 /* goes up when everybody has to be ready anew */
static uint32_t s_lobbyNumber;          /* the host's: of the lobby packets; a guest's: the newest it has */
static int s_changed;                   /* something is worth telling at once */
static double s_announced, s_told, s_phaseSince;
static NetGame s_asked;                 /* the game that is being joined */
static double s_wanted;
static OsNetAddr s_better;              /* a guest's: a better way to its host, which it has asked to be used */
static uint8_t s_buffer[OS_NET_MAX_DATA];

void NetSession_Setup(int (*fitCar)(int car, int carClass), uint32_t dataId)
{
    s_fit = fitCar;
    s_dataId = dataId;
}

/* ---- packets ---- */
static uint32_t now_low(void) { return (uint32_t)(uint64_t)os_net_ms(); }

Wire net_begin(int type, const Peer *to)
{
    Wire w = { s_buffer, s_buffer + sizeof s_buffer, 0 };
    uint32_t echo = 0;

    /* The peer's own time, moved on by how long it has lain here: what it is short of the peer's clock when it
       comes back is the way there and back. */
    if (to && to->theirTime)
        echo = to->theirTime + (uint32_t)(os_net_ms() - to->heard);
    wire_put(&w, MAGIC, 2);
    wire_put(&w, VERSION, 1);
    wire_put(&w, (uint32_t)type, 1);
    wire_put(&w, g_net.session, 4);
    wire_put(&w, (uint32_t)g_net.me, 1);
    wire_put(&w, now_low() | 1u, 4);
    wire_put(&w, echo, 4);
    return w;
}

/* Nothing comes any more by the way that is used, and there is a spare one. */
static int quiet(const Peer *p) { return p->spare.ip && p->spareCame > 0.0 && os_net_ms() - p->came > QUIET_MS; }

int net_end(Wire *w, const Peer *to)
{
    int n = (int)(w->p - s_buffer);

    if (w->bad)
        return -1;
    if (to && (quiet(to) || (to->spare.ip && os_net_ms() < to->deaf))) {
        /* By both, until it is known that the better one works again. Whether it went out is then the spare one's to
           say: the other takes everything and may lose it. */
        os_net_send(&to->at, s_buffer, n);
        return os_net_send(&to->spare, s_buffer, n);
    }
    if (to)
        return os_net_send(&to->at, s_buffer, n);
    os_net_send_all(s_buffer, n);
    return 0;
}

float net_rtt_least(const Peer *p)
{
    int n = p->rtts < NET_SAMPLES ? p->rtts : NET_SAMPLES;
    float least = -1.0f;

    for (int i = 0; i < n; i++)
        if (least < 0.0f || p->rtt[i] < least)
            least = p->rtt[i];
    return least;
}

float net_rtt_jitter(const Peer *p)
{
    int n = p->rtts < NET_SAMPLES ? p->rtts : NET_SAMPLES;
    float least = net_rtt_least(p), sum = 0.0f;

    for (int i = 0; i < n; i++)
        sum += p->rtt[i] - least;
    return n ? sum / (float)n : 0.0f;
}

/* Something came from a peer. */
static void heard(Peer *p, uint32_t time, uint32_t echo)
{
    p->heard = os_net_ms();
    p->theirTime = time;
    if (echo) {
        int32_t rtt = (int32_t)(now_low() - echo);

        if (rtt >= 0 && rtt < 10000)
            p->rtt[p->rtts++ % NET_SAMPLES] = (float)rtt;
    }
}

static void put_name(Wire *w, const char *name) { wire_bytes(w, name, NET_NAME); }

static void get_name(Wire *w, char *name)
{
    const uint8_t *p = wire_take(w, NET_NAME);

    memset(name, 0, NET_NAME);
    if (p)
        memcpy(name, p, NET_NAME - 1);
}

static void refuse(const OsNetAddr *to, int why)
{
    Peer p = { .at = *to };
    Wire w = net_begin(PK_REFUSE, &p);

    wire_put(&w, (uint32_t)why, 1);
    net_end(&w, &p);
}

/* ---- the state of things ---- */
static void forget_everything(void)
{
    memset(&g_net.lobby, 0, sizeof g_net.lobby);
    memset(g_netPeer, 0, sizeof g_netPeer);
    g_net.host = 0;
    g_net.me = 0;
    g_net.session = 0;
    s_rules = 0;
    s_lobbyNumber = 0;
    s_better = (OsNetAddr){ 0 };
    s_announced = s_told = s_wanted = -1e9;
    s_own.ready = s_own.loaded = s_own.done = 0;
    net_race_reset();
}

/* The game is over for this machine. */
static void end_with(int why)
{
    forget_everything();
    os_net_close();
    net_race_free();
    g_net.state = NET_OFF;
    g_net.ended = why;
}

static int open_network(const NetPlayer *own, int host)
{
    if (g_net.state != NET_OFF)
        NetSession_Leave();
    forget_everything();
    s_own = *own;
    s_own.present = 1;
    s_own.ready = s_own.loaded = s_own.done = 0;
    s_own.name[NET_NAME - 1] = 0;
    g_net.games = 0;
    g_net.ended = NET_END_NONE;
    if (os_net_open(host) != 0) {
        g_net.ended = NET_END_NO_NETWORK;
        return -1;
    }
    return 0;
}

int NetSession_Host(const NetPlayer *own, int course, int carClass)
{
    if (open_network(own, 1) != 0)
        return -1;
    g_net.state = NET_IN_GAME;
    g_net.host = 1;
    g_net.session = (uint32_t)(os_net_id() ^ os_net_id() >> 32) + now_low();
    g_net.lobby.course = (uint8_t)course;
    g_net.lobby.carClass = (uint8_t)carClass;
    s_own.car = (uint8_t)s_fit(s_own.car, carClass);
    g_net.lobby.player[0] = s_own;
    os_net_playing(1);
    return 0;
}

int NetSession_Search(const NetPlayer *own)
{
    if (open_network(own, 0) != 0)
        return -1;
    g_net.state = NET_SEARCHING;
    return 0;
}

void NetSession_Join(const NetGame *game)
{
    if (g_net.state != NET_SEARCHING)
        return;
    if (!game->same) {
        g_net.ended = NET_END_VERSION;
        return;
    }
    s_asked = *game;
    forget_everything();
    g_net.ended = NET_END_NONE;
    g_net.session = s_asked.session;
    g_netPeer[0].at = s_asked.at;
    g_netPeer[0].heard = g_netPeer[0].came = g_netPeer[0].since = os_net_ms();
    g_net.state = NET_JOINING;
}

/* The search goes on after a game could not be joined, or was left by its host. */
static void search_again(int why)
{
    forget_everything();
    os_net_playing(0);
    g_net.games = 0;
    g_net.state = NET_SEARCHING;
    g_net.ended = why;
}

static void say_leaving(const Peer *to)
{
    for (int i = 0; i < 3; i++) {       /* nobody will say it again */
        Wire w = net_begin(PK_LEAVE, to);
        net_end(&w, to);
    }
}

void NetSession_Leave(void)
{
    if (g_net.state == NET_OFF)
        return;
    if (g_net.state != NET_SEARCHING) {
        if (!g_net.host)
            say_leaving(&g_netPeer[0]);
        for (int i = 1; g_net.host && i < NET_PLAYERS; i++)
            if (g_net.lobby.player[i].present)
                say_leaving(&g_netPeer[i]);
    }
    end_with(NET_END_NONE);
}

int NetSession_Players(void)
{
    int n = 0;

    for (int i = 0; i < NET_PLAYERS; i++)
        n += g_net.lobby.player[i].present;
    return n;
}

int NetSession_IsRacer(int player) { return g_net.lobby.racers >> player & 1; }

/* ---- the lobby ---- */
void NetSession_SetCar(int car, int colour, int manual)
{
    if (g_net.lobby.phase != NET_PHASE_LOBBY)
        return;
    s_own.car = (uint8_t)s_fit(car, g_net.lobby.carClass);
    s_own.colour = (uint8_t)colour;
    s_own.manual = (uint8_t)manual;
    s_own.ready = 0;
    *NetSession_Me() = s_own;
    s_changed = 1;
}

void NetSession_SetReady(int ready)
{
    if (g_net.lobby.phase != NET_PHASE_LOBBY)
        return;
    s_own.ready = ready != 0;
    *NetSession_Me() = s_own;
    s_changed = 1;
}

void NetSession_SetRace(int course, int carClass, int catchUp)
{
    NetLobby *l = &g_net.lobby;

    if (!g_net.host || l->phase != NET_PHASE_LOBBY)
        return;
    if (l->carClass != carClass) {
        l->carClass = (uint8_t)carClass;
        s_rules++;
        for (int i = 0; i < NET_PLAYERS; i++) {
            NetPlayer *p = &l->player[i];
            if (p->present)
                p->car = (uint8_t)s_fit(p->car, carClass);
            p->ready = 0;
        }
        s_own.car = l->player[0].car;
        s_own.ready = 0;
    }
    l->course = (uint8_t)course;
    l->catchUp = (uint8_t)catchUp;
    s_changed = 1;
}

int NetSession_CanStart(void)
{
    const NetLobby *l = &g_net.lobby;

    if (g_net.state != NET_IN_GAME || !g_net.host || l->phase != NET_PHASE_LOBBY || NetSession_Players() < 2)
        return 0;
    for (int i = 0; i < NET_PLAYERS; i++)
        if (l->player[i].present && !l->player[i].ready)
            return 0;
    return 1;
}

/* The ticks that a player's controls wait, so that on most of them they are there in time and nobody has to guess:
   the way to the host. One that waits longer than three is felt, and guessing is better. */
static int delay_for(const Peer *p)
{
    float ticks = (net_rtt_least(p) * 0.5f + net_rtt_jitter(p)) / (float)NET_TICK_MS;

    return ticks > 2.0f ? 3 : ticks > 1.0f ? 2 : 1;
}

void NetSession_Start(uint32_t seed)
{
    NetLobby *l = &g_net.lobby;

    if (!NetSession_CanStart())
        return;
    l->player[0].delay = 1;
    l->racers = 0;
    for (int i = 0; i < NET_PLAYERS; i++) {
        NetPlayer *p = &l->player[i];
        p->ready = p->loaded = p->done = 0;
        l->racers |= (uint8_t)(p->present << i);
        if (i && p->present) {
            p->delay = (uint8_t)delay_for(&g_netPeer[i]);
            if (p->delay > l->player[0].delay)
                l->player[0].delay = p->delay;
        }
    }
    s_own.ready = s_own.loaded = s_own.done = 0;
    s_own.delay = l->player[0].delay;
    if (++l->race == 0)
        l->race = 1;
    l->seed = seed;
    l->phase = NET_PHASE_LOADING;
    s_rules++;
    s_phaseSince = os_net_ms();
    net_race_reset();
    s_changed = 1;
}

void NetSession_SetLoaded(void)
{
    s_own.loaded = NetSession_Me()->loaded = g_net.lobby.race;
    s_changed = 1;
}

void NetSession_SetDone(void)
{
    if (s_own.done == g_net.lobby.race)
        return;
    s_own.done = NetSession_Me()->done = g_net.lobby.race;
    s_changed = 1;
}

/* The host's, after a race. Who has left it is forgotten now, and everybody has to be ready anew. */
static void open_lobby(void)
{
    NetLobby *l = &g_net.lobby;

    l->phase = NET_PHASE_LOBBY;
    s_rules++;
    s_own.ready = 0;
    for (int i = 0; i < NET_PLAYERS; i++)
        if (l->player[i].present)
            l->player[i].ready = 0;
        else
            memset(&l->player[i], 0, sizeof l->player[i]);
    s_changed = 1;
}

void NetSession_CallOff(void)
{
    if (g_net.state == NET_IN_GAME && g_net.host && g_net.lobby.phase == NET_PHASE_RACE && s_own.done != g_net.lobby.race)
        open_lobby();
}

/* The lobby is open, and the host has not seen the race's end. */
int NetSession_CalledOff(void)
{
    return g_net.state == NET_IN_GAME && g_net.lobby.phase == NET_PHASE_LOBBY && g_net.lobby.player[0].done != g_net.lobby.race;
}

/* ---- telling the others ---- */
static void send_here(const Peer *to)
{
    const NetLobby *l = &g_net.lobby;
    Wire w = net_begin(PK_HERE, to);

    wire_put(&w, s_dataId, 4);
    wire_put(&w, (uint32_t)NetSession_Players(), 1);
    wire_put(&w, l->course, 1);
    wire_put(&w, l->carClass, 1);
    wire_put(&w, l->phase != NET_PHASE_LOBBY, 1);
    put_name(&w, l->player[0].name);
    net_end(&w, to);
}

static void put_player(Wire *w, const NetPlayer *p)
{
    wire_put(w, p->present, 1);
    wire_put(w, p->car, 1);
    wire_put(w, p->colour, 1);
    wire_put(w, p->manual, 1);
    wire_put(w, p->ready, 1);
    wire_put(w, p->loaded, 1);
    wire_put(w, p->done, 1);
    wire_put(w, p->delay, 1);
    wire_put(w, p->ping, 2);
    put_name(w, p->name);
}

static NetPlayer get_player(Wire *w)
{
    NetPlayer p = { 0 };

    p.present = wire_get(w, 1) != 0;
    p.car = (uint8_t)wire_get(w, 1);
    p.colour = (uint8_t)wire_get(w, 1);
    p.manual = wire_get(w, 1) != 0;
    p.ready = wire_get(w, 1) != 0;
    p.loaded = (uint8_t)wire_get(w, 1);
    p.done = (uint8_t)wire_get(w, 1);
    p.delay = (uint8_t)wire_get(w, 1);
    p.ping = (uint16_t)wire_get(w, 2);
    get_name(w, p.name);
    if (p.colour > 24)
        p.colour = 0;
    if (p.delay > 8)
        p.delay = 8;
    return p;
}

static void send_lobby(int player)
{
    const NetLobby *l = &g_net.lobby;
    Wire w = net_begin(PK_LOBBY, &g_netPeer[player]);

    wire_put(&w, ++s_lobbyNumber, 4);
    wire_put(&w, (uint32_t)player, 1);
    wire_put(&w, s_rules, 1);
    wire_put(&w, l->phase, 1);
    wire_put(&w, l->race, 1);
    wire_put(&w, l->course, 1);
    wire_put(&w, l->carClass, 1);
    wire_put(&w, l->catchUp, 1);
    wire_put(&w, l->racers, 1);
    wire_put(&w, l->seed, 4);
    for (int i = 0; i < NET_PLAYERS; i++)
        put_player(&w, &l->player[i]);
    net_end(&w, &g_netPeer[player]);
}

static void send_player(void)
{
    Wire w = net_begin(PK_PLAYER, &g_netPeer[0]);

    wire_put(&w, s_rules, 1);
    put_player(&w, &s_own);
    net_end(&w, &g_netPeer[0]);
}

static void send_join(const Peer *to)
{
    uint64_t id = os_net_id();
    Wire w = net_begin(PK_JOIN, to);

    wire_put(&w, s_dataId, 4);
    wire_put(&w, (uint32_t)id, 4);
    wire_put(&w, (uint32_t)(id >> 32), 4);
    put_player(&w, &s_own);
    net_end(&w, to);
}

/* ---- hearing from them ---- */
static int same_address(const OsNetAddr *a, const OsNetAddr *b) { return a->ip == b->ip && a->port == b->port; }

/* Another way to the same machine from now on. Bluetooth, if it was that, stays as the spare one. */
static void go_by(Peer *p, OsNetAddr at)
{
    OsNetAddr was = p->at;

    p->at = at;
    p->rtts = 0;                        /* measured anew */
    p->theirTime = 0;
    p->heard = p->came = p->since = os_net_ms();
    p->deaf = 0.0;
    if (os_net_rank(&at) == 0) {
        p->spare = (OsNetAddr){ 0 };
    } else if (os_net_rank(&was) == 0) {
        p->spare = was;
        p->spareCame = p->spareSince = p->heard;
        p->spareTold = -1e9;
    }
}

/* Something came from a peer by one of its two ways. The spare one's time is not the way's that is used. */
static void heard_by(Peer *p, const OsNetAddr *from, uint32_t time, uint32_t echo)
{
    int by_spare = !same_address(from, &p->at);

    heard(p, time, by_spare && !quiet(p) ? 0 : echo);
    if (by_spare)
        p->spareCame = p->heard;
    else
        p->came = p->heard;
}

static int is_spare(const Peer *p, const OsNetAddr *from) { return p->spare.ip && same_address(&p->spare, from); }

/* The host's: which guest a packet is from. A machine that comes with another address, having changed its network,
   is a stranger, and joins anew. */
static int guest_at(const OsNetAddr *from)
{
    for (int i = 1; i < NET_PLAYERS; i++)
        if (g_net.lobby.player[i].present && (same_address(&g_netPeer[i].at, from) || is_spare(&g_netPeer[i], from)))
            return i;
    return -1;
}

static void drop_guest(int i)
{
    if (g_net.lobby.phase == NET_PHASE_LOBBY)
        memset(&g_net.lobby.player[i], 0, sizeof g_net.lobby.player[i]);
    else
        g_net.lobby.player[i].present = 0;
    memset(&g_netPeer[i], 0, sizeof g_netPeer[i]);
    s_changed = 1;
}

/* What a guest says of itself, as far as the host takes it. */
static void take_own_part(int i, const NetPlayer *said, int rules)
{
    NetPlayer *p = &g_net.lobby.player[i];

    if (g_net.lobby.phase == NET_PHASE_LOBBY) {
        int car = s_fit(said->car, g_net.lobby.carClass);
        int ready = said->ready && rules == s_rules && car == said->car;

        if (p->car != car || p->colour != said->colour || p->manual != said->manual || p->ready != ready)
            s_changed = 1;
        p->car = (uint8_t)car;
        p->colour = said->colour;
        p->manual = said->manual;
        p->ready = (uint8_t)ready;
    }
    p->loaded = said->loaded;
    p->done = said->done;
}

static void take_join(Wire *w, const OsNetAddr *from, uint32_t time)
{
    uint32_t data = wire_get(w, 4);
    uint64_t id = wire_get(w, 4);
    NetPlayer said;
    int free = -1;

    id |= (uint64_t)wire_get(w, 4) << 32;
    said = get_player(w);
    if (w->bad)
        return;
    if (data != s_dataId) {
        refuse(from, NET_END_VERSION);
        return;
    }
    for (int i = NET_PLAYERS - 1; i > 0; i--) {
        if (g_net.lobby.player[i].present && g_netPeer[i].id == id) {
            if (os_net_rank(from) > os_net_rank(&g_netPeer[i].at) || (os_net_rank(from) > 0 && quiet(&g_netPeer[i])))
                go_by(&g_netPeer[i], *from);    /* it has found a better way here, and keeps its place */
            if (same_address(&g_netPeer[i].at, from)) {
                send_lobby(i);          /* it has not heard yet */
                return;
            }
            drop_guest(i);              /* the same machine from another address */
        }
        if (!g_net.lobby.player[i].present)
            free = i;
    }
    if (g_net.lobby.phase != NET_PHASE_LOBBY) {
        refuse(from, NET_END_RACING);
        return;
    }
    if (free < 0) {
        refuse(from, NET_END_FULL);
        return;
    }
    memset(&g_netPeer[free], 0, sizeof g_netPeer[free]);
    g_netPeer[free].at = *from;
    g_netPeer[free].id = id;
    heard_by(&g_netPeer[free], from, time, 0);
    said.present = 1;
    said.ready = said.loaded = said.done = 0;
    said.car = (uint8_t)s_fit(said.car, g_net.lobby.carClass);
    g_net.lobby.player[free] = said;
    send_lobby(free);
    s_changed = 1;
}

static void take_here(Wire *w, const OsNetAddr *from, uint32_t session)
{
    NetGame g = { .session = session, .at = *from, .heard = os_net_ms() };
    int i;

    g.same = wire_get(w, 4) == s_dataId;
    g.players = (uint8_t)wire_get(w, 1);
    g.course = (uint8_t)wire_get(w, 1);
    g.carClass = (uint8_t)wire_get(w, 1);
    g.racing = wire_get(w, 1) != 0;
    get_name(w, g.host);
    if (w->bad)
        return;
    for (i = 0; i < g_net.games; i++)
        if (g_net.found[i].session == session)
            break;
    if (i == NET_GAMES)
        return;
    g.heardThere = g.heard;
    /* A host is heard by every way there is to it: the one that was first stays, unless it is silent now or the other is
       better. */
    if (i < g_net.games) {
        const NetGame *had = &g_net.found[i];

        if (g.heard - had->heardThere < FORGET_MS && os_net_rank(from) <= os_net_rank(&had->at)) {
            g.at = had->at;
            if (!same_address(&had->at, from))
                g.heardThere = had->heardThere;
        }
    } else {
        g_net.games++;
    }
    g_net.found[i] = g;
}

static void take_lobby(Wire *w)
{
    NetLobby l = { 0 };
    uint32_t number = wire_get(w, 4);
    int me = (int)wire_get(w, 1);
    int rules = (int)wire_get(w, 1);

    l.phase = (uint8_t)wire_get(w, 1);
    l.race = (uint8_t)wire_get(w, 1);
    l.course = (uint8_t)wire_get(w, 1);
    l.carClass = (uint8_t)wire_get(w, 1);
    l.catchUp = (uint8_t)(wire_get(w, 1) & 3);
    l.racers = (uint8_t)wire_get(w, 1);
    l.seed = wire_get(w, 4);
    for (int i = 0; i < NET_PLAYERS; i++)
        l.player[i] = get_player(w);
    if (w->bad || me < 1 || me >= NET_PLAYERS || !l.player[me].present || l.phase > NET_PHASE_RACE)
        return;
    if (g_net.state == NET_IN_GAME && (int32_t)(number - s_lobbyNumber) <= 0)
        return;                         /* overtaken by a newer one */
    if (g_net.state == NET_JOINING) {
        g_net.state = NET_IN_GAME;
        os_net_playing(1);
        s_rules = (uint8_t)(rules - 1);
    }
    s_lobbyNumber = number;
    if (l.race != g_net.lobby.race)
        net_race_reset();
    if (rules != s_rules) {
        s_rules = (uint8_t)rules;
        s_own.ready = 0;
        s_own.car = (uint8_t)s_fit(s_own.car, l.carClass);
        s_changed = 1;
    }
    s_own.delay = l.player[me].delay;
    s_own.ping = l.player[me].ping;
    if (l.phase != NET_PHASE_LOBBY) {
        /* What is raced with is what the host had when it started the race: a change that crossed that on its way
           comes too late. */
        s_own.car = l.player[me].car;
        s_own.colour = l.player[me].colour;
        s_own.manual = l.player[me].manual;
        s_own.ready = 0;
    }
    /* Otherwise the player's own part is the player's: the host's copy of it is older. */
    l.player[me] = s_own;
    g_net.lobby = l;
    g_net.me = me;
}

/* A guest that came by a slow way, because it was there first, goes over to a better one while everybody is in the
   lobby. */
static int may_change_way(void)
{
    return g_net.state == NET_IN_GAME && !g_net.host && g_net.lobby.phase == NET_PHASE_LOBBY &&
           os_net_rank(&g_netPeer[0].at) < 2;
}

/* ---- the spare way ---- */
/* A guest that plays by Wi-Fi keeps its link by Bluetooth, and says so by it once a second, as the host does in answer.
   When the Wi-Fi falls silent in the middle of a race, both send by both ways until it is back. */
static void send_spare(Peer *p)
{
    uint64_t id = os_net_id();
    Peer by = *p;
    Wire w;

    by.at = p->spare;
    by.spare = (OsNetAddr){ 0 };
    w = net_begin(PK_SPARE, &by);
    wire_put(&w, (uint32_t)id, 4);
    wire_put(&w, (uint32_t)(id >> 32), 4);
    wire_put(&w, (uint32_t)p->wasQuiet, 1);
    net_end(&w, &by);
}

static void take_spare(Wire *w, const OsNetAddr *from)
{
    uint64_t id = wire_get(w, 4);
    Peer *p = NULL;
    int not_heard;

    id |= (uint64_t)wire_get(w, 4) << 32;
    not_heard = (int)wire_get(w, 1);
    if (w->bad || os_net_rank(from) != 0)
        return;
    if (!g_net.host && is_spare(&g_netPeer[0], from))
        p = &g_netPeer[0];
    for (int i = 1; g_net.host && i < NET_PLAYERS; i++)
        if (g_net.lobby.player[i].present && g_netPeer[i].id == id)
            p = &g_netPeer[i];
    if (!p || same_address(&p->at, from))
        return;
    if (!is_spare(p, from)) {
        p->spare = *from;
        p->spareSince = os_net_ms();
        p->spareTold = -1e9;
    }
    p->heard = p->spareCame = os_net_ms();
    p->deaf = not_heard ? p->heard + DEAF_MS : 0.0;
}

static void step_spare(Peer *p, double now)
{
    int is_quiet = quiet(p), lobby = g_net.lobby.phase == NET_PHASE_LOBBY;

    if (!p->spare.ip)
        return;
    if (lobby && now - (p->spareCame > p->spareSince ? p->spareCame : p->spareSince) > FORGET_MS) {
        if (p->spareCame > 0.0)
            p->since = now;             /* it was there: another is looked for */
        p->spare = (OsNetAddr){ 0 };
        return;
    }
    if (lobby && is_quiet && now - p->came > GIVE_UP_MS) {
        go_by(p, p->spare);
        return;
    }
    if (is_quiet != p->wasQuiet || now - p->spareTold >= ANNOUNCE_MS) {
        p->wasQuiet = is_quiet;
        p->spareTold = now;
        send_spare(p);
    }
}

static void send_invite(const Peer *to)
{
    uint8_t b[200];
    int n = os_net_direct_invite(b, sizeof b);

    if (n > 0 && n <= (int)sizeof b) {
        Wire w = net_begin(PK_INVITE, to);
        wire_put(&w, (uint32_t)n, 1);
        wire_bytes(&w, b, n);
        net_end(&w, to);
    }
}

static void take_packet(uint8_t *data, int size, const OsNetAddr *from)
{
    Wire w = { data, data + size, 0 };
    uint32_t magic = wire_get(&w, 2), version = wire_get(&w, 1), type = wire_get(&w, 1), session = wire_get(&w, 4);
    uint32_t time, echo;
    int player;

    wire_get(&w, 1);
    time = wire_get(&w, 4);
    echo = wire_get(&w, 4);
    if (w.bad || magic != MAGIC)
        return;
    if (type == PK_QUERY) {
        if (g_net.state == NET_IN_GAME && g_net.host) {
            Peer asker = { .at = *from };
            send_here(&asker);
        }
        return;
    }
    if (version != VERSION) {
        if (type == PK_JOIN && g_net.host && session == g_net.session)
            refuse(from, NET_END_VERSION);
        return;
    }
    if (type == PK_HERE) {
        if (g_net.state == NET_SEARCHING) {
            take_here(&w, from, session);
        } else if (may_change_way() && session == g_net.session && os_net_rank(from) > os_net_rank(&g_netPeer[0].at)) {
            Peer host = { .at = *from };
            s_better = *from;
            send_join(&host);           /* the host's answer, a lobby, comes by it: see below */
        } else if (g_net.state == NET_IN_GAME && !g_net.host && session == g_net.session && os_net_rank(from) == 0 &&
                   os_net_rank(&g_netPeer[0].at) > 0 && !is_spare(&g_netPeer[0], from)) {
            g_netPeer[0].spare = *from;
            g_netPeer[0].spareCame = 0.0;       /* (until it answers) */
            g_netPeer[0].spareSince = os_net_ms();
            g_netPeer[0].spareTold = -1e9;
        }
        return;
    }
    if (session != g_net.session || (g_net.state != NET_JOINING && g_net.state != NET_IN_GAME))
        return;
    if (type == PK_SPARE) {
        if (g_net.state == NET_IN_GAME)
            take_spare(&w, from);
        return;
    }
    if (g_net.host) {
        if (type == PK_JOIN) {
            take_join(&w, from, time);
            return;
        }
        player = guest_at(from);
        if (player < 0)
            return;
        heard_by(&g_netPeer[player], from, time, echo);
        if (type == PK_PLAYER) {
            int rules = (int)wire_get(&w, 1);
            NetPlayer said = get_player(&w);
            if (!w.bad)
                take_own_part(player, &said, rules);
        } else if (type == PK_LEAVE) {
            drop_guest(player);
        } else if (type == PK_WANT) {
            send_invite(&g_netPeer[player]);
        } else {
            net_race_packet((int)type, &w, player);
        }
        return;
    }
    if (type == PK_LOBBY && may_change_way() && s_better.ip && same_address(from, &s_better)) {
        go_by(&g_netPeer[0], *from);
        s_better = (OsNetAddr){ 0 };
    }
    if (!same_address(from, &g_netPeer[0].at) && !is_spare(&g_netPeer[0], from))
        return;
    heard_by(&g_netPeer[0], from, time, echo);
    switch (type) {
    case PK_REFUSE: {
        int why = (int)wire_get(&w, 1);
        search_again(why > NET_END_NONE && why <= NET_END_VERSION ? why : NET_END_LOST);
        break;
    }
    case PK_LEAVE:
        search_again(NET_END_HOST_LEFT);
        break;
    case PK_LOBBY:
        take_lobby(&w);
        break;
    case PK_INVITE: {
        int n = (int)wire_get(&w, 1);
        const uint8_t *p = wire_take(&w, n);
        if (p && may_change_way())
            os_net_direct_join(p, n);
        break;
    }
    default:
        if (g_net.state == NET_IN_GAME)
            net_race_packet((int)type, &w, 0);
        break;
    }
}

/* ---- the step ---- */
static void send_query(double now)
{
    if (now - s_announced >= ANNOUNCE_MS) {
        Wire w = net_begin(PK_QUERY, NULL);
        net_end(&w, NULL);
        s_announced = now;
    }
}

static void step_search(double now)
{
    int n = 0;

    for (int i = 0; i < g_net.games; i++)
        if (now - g_net.found[i].heard < FORGET_MS)
            g_net.found[n++] = g_net.found[i];
    g_net.games = n;
    send_query(now);
}

static void step_host(double now)
{
    NetLobby *l = &g_net.lobby;
    int all_loaded = 1, all_done = 1;

    for (int i = 1; i < NET_PLAYERS; i++) {
        if (!l->player[i].present)
            continue;
        if (now - g_netPeer[i].heard > SILENCE_MS) {
            drop_guest(i);
            continue;
        }
        step_spare(&g_netPeer[i], now);
        l->player[i].ping = (uint16_t)rr_clampi((int)net_rtt_least(&g_netPeer[i]), 0, 9999);
    }
    if (l->phase == NET_PHASE_LOADING && now - s_phaseSince > LOAD_MS)
        for (int i = 1; i < NET_PLAYERS; i++)
            if (l->player[i].present && l->player[i].loaded != l->race) {
                refuse(&g_netPeer[i].at, NET_END_LOST);
                drop_guest(i);
            }
    for (int i = 0; i < NET_PLAYERS; i++)
        if (l->player[i].present) {
            all_loaded &= l->player[i].loaded == l->race;
            all_done &= l->player[i].done == l->race;
        }
    if (l->phase == NET_PHASE_LOADING && all_loaded) {
        l->phase = NET_PHASE_RACE;
        s_changed = 1;
    } else if (l->phase == NET_PHASE_RACE) {
        if (l->player[0].done != l->race)
            s_phaseSince = now;         /* counts from the host's own end */
        if (all_done || now - s_phaseSince > END_MS)
            open_lobby();
    }

    if (l->phase == NET_PHASE_LOBBY && now - s_announced >= ANNOUNCE_MS) {
        send_here(NULL);
        s_announced = now;
    }
    if (s_changed || now - s_told >= REPEAT_MS) {
        for (int i = 1; i < NET_PLAYERS; i++)
            if (l->player[i].present)
                send_lobby(i);
        s_told = now;
        s_changed = 0;
    }
}

static void step_guest(double now)
{
    if (now - g_netPeer[0].heard > SILENCE_MS) {
        search_again(NET_END_LOST);
        return;
    }
    if (may_change_way() && os_net_rank(&g_netPeer[0].at) == 0)
        send_query(now);                /* by Bluetooth: is there no other way? */
    if (may_change_way() && os_net_rank(&g_netPeer[0].at) == 0 && now - s_wanted >= ANNOUNCE_MS) {
        s_wanted = now;
        if (os_net_direct_wanted()) {
            Wire w = net_begin(PK_WANT, &g_netPeer[0]);
            net_end(&w, &g_netPeer[0]);
        }
    }
    if (g_net.state == NET_IN_GAME)
        step_spare(&g_netPeer[0], now);
    if (!s_changed && now - s_told < REPEAT_MS)
        return;
    if (g_net.state == NET_JOINING)
        send_join(&g_netPeer[0]);
    else
        send_player();
    s_told = now;
    s_changed = 0;
}

/* A guest's: it needs nothing more than it has, or it is no time to look for it. */
static int settled(double now)
{
    const Peer *host = &g_netPeer[0];

    if (g_net.state != NET_IN_GAME)
        return 0;
    return g_net.lobby.phase != NET_PHASE_LOBBY ||
           (os_net_rank(&host->at) > 0 && ((host->spare.ip && host->spareCame > 0.0) || now - host->since > SPARE_MS));
}

void NetSession_Step(void)
{
    static uint8_t data[OS_NET_MAX_DATA];
    OsNetAddr from;
    double now;
    int n;

    if (g_net.state == NET_OFF)
        return;
    while (g_net.state != NET_OFF && (n = os_net_recv(&from, data, sizeof data)) >= 0)
        take_packet(data, n, &from);
    now = os_net_ms();
    if (g_net.state == NET_SEARCHING)
        step_search(now);
    else if (g_net.host)
        step_host(now);
    else if (g_net.state != NET_OFF)
        step_guest(now);
    if (!g_net.host)
        os_net_settled(settled(now));
    if (g_net.state == NET_IN_GAME && g_net.lobby.phase == NET_PHASE_RACE)
        net_race_step();            /* unless the race has done it already */
    os_net_poll();
}
