/* net.c: play with other machines nearby, over UDP on the local network.
 *
 * The PSP's ad hoc mode has three parts, and so has this. Groups: a machine looks for groups, joins
 * one by name and is then in touch with everyone in it. Datagrams: to one member by its 6-byte id,
 * or to all. Matching: one member shows itself as host, others ask to join it.
 *
 * Every program has a socket of its own, from which it sends everything, so the address a packet
 * comes from is the address its sender is reached at. A second socket hears what is sent to
 * everybody, by multicast and by broadcast. Several programs on one machine also find each other
 * over the loopback, for which their own sockets take one of a few known ports: that needs no
 * network at all.
 *
 * Whoever is in a group says so twice a second. Matching repeats what matters until it is
 * answered, and a side that hears from someone it does not know says so, which clears up whatever
 * a lost packet left behind. Nothing here waits; os_net_poll drives it all from the game's thread,
 * and the game's handlers are called only from there. */
#include <stdlib.h>
#include <time.h>

#include "host/host.h"
#include "os/os_int.h"

#define NET_GROUP   0xEFFF5253u         /* 239.255.82.83 */
#define NET_PORT    47682
#define NEAR_PORTS  8                   /* NET_PORT + 1 .. + 8: the programs' own sockets */
#define MS          1000000ull          /* our clock counts ns */

const OsNetId os_net_everyone = { { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF } };

/* ---- packets ---- */
/* magic 4, type 1, channel 1, product 10, group 8, sender 6 */
enum { HEAD = 30, PACKET_MAX = HEAD + 16 + OS_NET_MAX_DATA };
enum { P_QUERY = 1, P_BEACON, P_LEFT, P_DATA, P_MATCH };
/* in P_MATCH: what 1, 0, the request's number 2, length 2, data */
enum { M_HELLO = 1, M_JOIN, M_PENDING, M_ACCEPT, M_CONFIRM, M_DENY, M_CANCEL, M_PING, M_MEMBERS, M_BYE, M_GONE };
static const uint8_t k_magic[4] = { 'R', 'R', 'L', '1' };

static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static unsigned get16(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }

/* ---- state ---- */
typedef struct Peer {                   /* someone in our group */
    OsNetId   id;
    host_addr at;
    uint64_t  heard;                    /* 0: free */
} Peer;
enum { PEERS = 32, GROUPS = 16, EVENTS = 64, SOCKETS = 4, WAITING = 64, MATCHES = 2, MPEERS = 24 };

typedef struct Datagram {
    OsNetId  from;
    uint16_t port;
    int      len;
    uint8_t  data[OS_NET_MAX_DATA];
} Datagram;
typedef struct Socket {
    int       open;
    uint16_t  port;
    Datagram *q;                        /* WAITING of them */
    int       head, count;
} Socket;

typedef struct Event {
    int     match;                      /* -1: a group event; else the matching it belongs to */
    int     event, error, len;
    uint8_t mac[8];
    RR_ALIGN(8) uint8_t data[OS_MATCH_MAX_DATA];
} Event;

enum {
    MP_FREE,
    MP_SEEN,                            /* client: a host that shows itself */
    MP_ASKING,                          /* client: it has our request */
    MP_ASKED,                           /* host: its request waits for the player */
    MP_DENIED,                          /* host: its request was refused; it may not know yet */
    MP_ACCEPTING,                       /* host: accepted, not confirmed yet */
    MP_JOINED
};
typedef struct MatchPeer {
    int      state;
    OsNetId  id;
    uint16_t nonce;                     /* the number of the request this is about */
    int      tries;
    uint64_t heard, sent;
    int      len;                       /* what a repeat sends again */
    uint8_t  data[OS_MATCH_MAX_DATA];
} MatchPeer;
typedef struct Match {
    int      used, started, mode, max_peers, retries;
    uint64_t hello_ns, resend_ns, timeout_ns, next_hello, next_ping;
    OsMatchHandler handler;
    uint16_t nonce;
    int      hello_len;
    uint8_t  hello[OS_MATCH_MAX_DATA];
    MatchPeer p[MPEERS];
    int      nmembers;                  /* client: everyone in the session, as the host says */
    OsNetId  members[MPEERS + 1];
} Match;

static int        s_up, s_state, s_channel = 11;
static char       s_product[10], s_group[8];
static OsNetId    s_id;
static int        s_have_id;
static host_sock *s_own, *s_all;
static uint16_t   s_base = NET_PORT;
static void     (*s_handler)(int, int, void *);
static void      *s_arg;
static uint64_t   s_scan_end, s_scan_next, s_connect_at, s_beacon_next;
static Peer       s_peers[PEERS];
static OsNetGroup s_groups[GROUPS];
static int        s_ngroups;
static Event      s_events[EVENTS];
static int        s_ev_head, s_ev_count;
static Socket     s_socks[SOCKETS];
static Match      s_match[MATCHES];

static int same_id(const void *a, const void *b) { return memcmp(a, b, 6) == 0; }

static void need_id(void)
{
    uint64_t x;
    if (s_have_id)
        return;
    s_have_id = 1;
    /* (from the machine itself: two copies started alike must differ too) */
    x = host_ticks_ns() ^ (uint64_t)time(NULL) << 32 ^ (uint64_t)(uintptr_t)&x ^ (uint64_t)os_random_seed() << 16;
    x = (x ^ x >> 30) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ x >> 27) * 0x94D049BB133111EBull;
    x ^= x >> 31;
    memcpy(s_id.b, &x, 6);
    s_id.b[0] = 0x02;                   /* an address of nobody's making, and not a group's */
}

void os_net_local_id(uint8_t id[6])
{
    need_id();
    memcpy(id, s_id.b, 6);
}

int os_net_channel(void) { return s_channel; }
int os_net_state(void) { return s_state; }
int os_net_busy(void) { return s_up && (s_state == OS_NET_CONNECTED || s_connect_at); }

/* ---- events for the game ---- */
static void push_event(int match, int event, const void *mac, int len, const void *data)
{
    Event *e;
    if (s_ev_count == EVENTS)
        return;
    e = &s_events[(s_ev_head + s_ev_count++) % EVENTS];
    memset(e, 0, sizeof *e);
    e->match = match;
    e->event = event;
    if (mac)
        memcpy(e->mac, mac, 6);
    if (data && len > 0) {
        e->len = len > OS_MATCH_MAX_DATA ? OS_MATCH_MAX_DATA : len;
        memcpy(e->data, data, (size_t)e->len);
    }
}

static void deliver(void)
{
    static Event e;
    static int inside;
    int n = s_ev_count;                 /* those a handler causes wait for the next time */
    if (inside)
        return;
    inside = 1;
    while (n-- > 0 && s_ev_count) {
        e = s_events[s_ev_head];
        s_ev_head = (s_ev_head + 1) % EVENTS;
        s_ev_count--;
        if (e.match < 0) {
            if (s_handler)
                s_handler(e.event, e.error, s_arg);
        } else if (s_match[e.match].started && s_match[e.match].handler) {
            s_match[e.match].handler(e.match + 1, e.event, e.mac, e.len, e.len ? e.data : NULL);
        }
    }
    inside = 0;
}

/* ---- sending ---- */
static uint8_t *head(uint8_t *p, int type)
{
    memcpy(p, k_magic, 4);
    p[4] = (uint8_t)type;
    p[5] = (uint8_t)s_channel;
    memcpy(p + 6, s_product, 10);
    memcpy(p + 16, s_group, 8);
    memcpy(p + 24, s_id.b, 6);
    return p + HEAD;
}

static void send_near_and_far(int type)
{
    uint8_t p[HEAD];
    host_addr a;
    int i;
    head(p, type);
    a.port = s_base;
    a.ip = NET_GROUP;
    host_udp_send(s_own, &a, p, HEAD);
    a.ip = 0xFFFFFFFFu;
    host_udp_send(s_own, &a, p, HEAD);
    for (i = 0; i < PEERS; i++)         /* an iPhone hears nothing that is sent to everybody */
        if (s_peers[i].heard)
            host_udp_send(s_own, &s_peers[i].at, p, HEAD);
    a.ip = 0x7F000001u;
    for (i = 1; i <= NEAR_PORTS; i++) {
        a.port = (uint16_t)(s_base + i);
        if (a.port != host_udp_port(s_own))
            host_udp_send(s_own, &a, p, HEAD);
    }
}

static Peer *peer_of(const void *id)
{
    int i;
    for (i = 0; i < PEERS; i++)
        if (s_peers[i].heard && same_id(s_peers[i].id.b, id))
            return &s_peers[i];
    return NULL;
}

static void match_send(const void *to, int what, unsigned nonce, const void *data, int len)
{
    uint8_t p[HEAD + 6 + OS_MATCH_MAX_DATA], *q;
    Peer *k = peer_of(to);
    if (!k)
        return;
    q = head(p, P_MATCH);
    q[0] = (uint8_t)what;
    q[1] = 0;
    put16(q + 2, nonce);
    put16(q + 4, (unsigned)len);
    if (len)
        memcpy(q + 6, data, (size_t)len);
    host_udp_send(s_own, &k->at, p, HEAD + 6 + len);
}

/* ---- matching ---- */
static MatchPeer *mp_find(Match *m, const void *id)
{
    int i;
    for (i = 0; i < MPEERS; i++)
        if (m->p[i].state != MP_FREE && same_id(m->p[i].id.b, id))
            return &m->p[i];
    return NULL;
}

static MatchPeer *mp_new(Match *m, const void *id)
{
    int i, pass;
    /* a free place, else that of someone refused */
    for (pass = 0; pass < 2; pass++)
        for (i = 0; i < MPEERS; i++)
            if (m->p[i].state == (pass ? MP_DENIED : MP_FREE)) {
                memset(&m->p[i], 0, sizeof m->p[i]);
                memcpy(m->p[i].id.b, id, 6);
                return &m->p[i];
            }
    return NULL;
}

static int is_member(const MatchPeer *p) { return p->state == MP_ACCEPTING || p->state == MP_JOINED; }

static int count_members(const Match *m)
{
    int i, n = 0;
    for (i = 0; i < MPEERS; i++)
        n += is_member(&m->p[i]);
    return n;
}

/* the host first, then those who have joined */
static int host_members(const Match *m, OsNetId out[MPEERS + 1])
{
    int i, n = 0;
    out[n++] = s_id;
    for (i = 0; i < MPEERS; i++)
        if (m->p[i].state == MP_JOINED)
            out[n++] = m->p[i].id;
    return n;
}

static void tell_members(Match *m)
{
    OsNetId all[MPEERS + 1];
    int i, n = host_members(m, all);
    for (i = 0; i < MPEERS; i++)
        if (m->p[i].state == MP_JOINED)
            match_send(m->p[i].id.b, M_MEMBERS, m->p[i].nonce, all, n * 6);
}

static void drop(Match *m, MatchPeer *p, int event)
{
    int member = is_member(p);
    push_event((int)(m - s_match), event, p->id.b, 0, NULL);
    p->state = MP_FREE;
    if (member && m->mode == OS_MATCH_HOST)
        tell_members(m);
}

static void host_hears(Match *m, const uint8_t *from, int what, unsigned nonce, const uint8_t *data, int len, uint64_t now)
{
    MatchPeer *p = mp_find(m, from);
    int id = (int)(m - s_match);
    switch (what) {
    case M_JOIN:
        if (p && p->nonce == nonce) {   /* asked before: tell again how it stands */
            p->heard = now;
            if (is_member(p))
                match_send(from, M_ACCEPT, nonce, p->data, p->len);
            else
                match_send(from, p->state == MP_DENIED ? M_DENY : M_PENDING, nonce, NULL, 0);
            return;
        }
        if (p && is_member(p))          /* it left without our hearing of it, and is back */
            drop(m, p, OS_MATCH_EV_LEAVE);
        else if (p)
            p->state = MP_FREE;
        if (count_members(m) >= m->max_peers - 1 || !(p = mp_new(m, from))) {
            match_send(from, M_DENY, nonce, NULL, 0);
            return;
        }
        p->state = MP_ASKED;
        p->nonce = (uint16_t)nonce;
        p->heard = now;
        match_send(from, M_PENDING, nonce, NULL, 0);
        push_event(id, OS_MATCH_EV_REQUEST, from, len, data);
        return;
    case M_CONFIRM:
    case M_PING:
        if (p && is_member(p) && p->nonce == nonce) {
            p->heard = now;
            if (p->state == MP_ACCEPTING) {
                p->state = MP_JOINED;
                push_event(id, OS_MATCH_EV_ESTABLISHED, from, 0, NULL);
                tell_members(m);
            }
        } else if (what == M_PING) {
            match_send(from, M_GONE, nonce, NULL, 0);
        }
        return;
    case M_CANCEL:
    case M_BYE:
    case M_GONE:
        if (!p || (what != M_BYE && p->nonce != nonce))
            return;
        if (is_member(p))
            drop(m, p, what == M_BYE ? OS_MATCH_EV_BYE : OS_MATCH_EV_LEAVE);
        else if (p->state == MP_ASKED)
            drop(m, p, OS_MATCH_EV_CANCEL);
        else
            p->state = MP_FREE;
        return;
    }
}

static void client_hears(Match *m, const uint8_t *from, int what, unsigned nonce, const uint8_t *data, int len, uint64_t now)
{
    MatchPeer *p = mp_find(m, from);
    int id = (int)(m - s_match), i, self = 0;
    int ours = p && (p->state == MP_ASKING || p->state == MP_JOINED) && p->nonce == nonce;
    switch (what) {
    case M_HELLO:
        if (!p) {
            if (!(p = mp_new(m, from)))
                return;
            p->state = MP_SEEN;
        }
        if (p->state == MP_SEEN)
            p->heard = now;
        push_event(id, OS_MATCH_EV_HELLO, from, len, data);
        return;
    case M_PENDING:
        if (ours) {
            p->heard = now;
            p->tries = 0;
        }
        return;
    case M_ACCEPT:
        if (!ours) {
            match_send(from, M_GONE, nonce, NULL, 0);
            return;
        }
        p->heard = now;
        match_send(from, M_CONFIRM, nonce, NULL, 0);
        if (p->state == MP_ASKING) {
            p->state = MP_JOINED;
            m->nmembers = 2;
            m->members[0] = p->id;
            m->members[1] = s_id;
            push_event(id, OS_MATCH_EV_ACCEPT, from, len, data);
            push_event(id, OS_MATCH_EV_ESTABLISHED, from, 0, NULL);
        }
        return;
    case M_DENY:
        if (ours && p->state == MP_ASKING) {
            p->state = MP_SEEN;
            p->heard = now;
            push_event(id, OS_MATCH_EV_DENY, from, 0, NULL);
        }
        return;
    case M_CANCEL:                      /* put out, or lost by a host that is still there */
    case M_GONE:
        if (ours && p->state == MP_JOINED) {
            p->state = MP_SEEN;
            p->heard = now;
            m->nmembers = 0;
            push_event(id, OS_MATCH_EV_LEAVE, from, 0, NULL);
        }
        return;
    case M_PING:
        if (ours)
            p->heard = now;
        else
            match_send(from, M_GONE, nonce, NULL, 0);
        return;
    case M_MEMBERS:
        if (!ours || p->state != MP_JOINED || len % 6 || len / 6 > MPEERS)
            return;
        p->heard = now;
        m->nmembers = len / 6;
        memcpy(m->members, data, (size_t)len);
        for (i = 0; i < m->nmembers; i++)
            self |= same_id(m->members[i].b, s_id.b);
        if (!self)
            m->members[m->nmembers++] = s_id;
        return;
    case M_BYE:
        if (!p)
            return;
        if (p->state == MP_JOINED) {
            m->nmembers = 0;
            push_event(id, OS_MATCH_EV_BYE, from, 0, NULL);
        } else if (p->state == MP_ASKING) {
            push_event(id, OS_MATCH_EV_DENY, from, 0, NULL);
        }
        push_event(id, OS_MATCH_EV_HELLO, from, 0, NULL);       /* it is no longer to be seen */
        p->state = MP_FREE;
        return;
    }
}

static void match_hears(const uint8_t *from, const uint8_t *q, int n, uint64_t now)
{
    int i, len;
    if (n < 6)
        return;
    len = (int)get16(q + 4);
    if (len > OS_MATCH_MAX_DATA || len != n - 6)
        return;
    for (i = 0; i < MATCHES; i++) {
        if (!s_match[i].started)
            continue;
        if (s_match[i].mode == OS_MATCH_HOST)
            host_hears(&s_match[i], from, q[0], get16(q + 2), q + 6, len, now);
        else
            client_hears(&s_match[i], from, q[0], get16(q + 2), q + 6, len, now);
    }
}

static void match_step(Match *m, uint64_t now)
{
    int i, id = (int)(m - s_match), ping = now >= m->next_ping;
    if (ping)
        m->next_ping = now + 1000 * MS;
    if (m->mode == OS_MATCH_HOST && now >= m->next_hello) {
        m->next_hello = now + m->hello_ns;
        for (i = 0; i < PEERS; i++)
            if (s_peers[i].heard)
                match_send(s_peers[i].id.b, M_HELLO, 0, m->hello, m->hello_len);
    }
    for (i = 0; i < MPEERS; i++) {
        MatchPeer *p = &m->p[i];
        uint64_t quiet = now > p->heard ? now - p->heard : 0;
        switch (p->state) {
        case MP_SEEN:
            if (quiet > 5000 * MS) {
                push_event(id, OS_MATCH_EV_HELLO, p->id.b, 0, NULL);
                p->state = MP_FREE;
            }
            break;
        case MP_ASKING:
        case MP_ACCEPTING:
            if (now < p->sent + m->resend_ns)
                break;
            if (++p->tries > m->retries * 2) {
                push_event(id, OS_MATCH_EV_TIMEOUT, p->id.b, 0, NULL);
                p->state = p->state == MP_ASKING ? MP_SEEN : MP_FREE;
                break;
            }
            p->sent = now;
            match_send(p->id.b, p->state == MP_ASKING ? M_JOIN : M_ACCEPT, p->nonce, p->data, p->len);
            break;
        case MP_ASKED:                  /* it repeats its request as long as it wants it */
            if (quiet > 5000 * MS)
                drop(m, p, OS_MATCH_EV_CANCEL);
            break;
        case MP_DENIED:
            if (quiet > 10000 * MS)
                p->state = MP_FREE;
            break;
        case MP_JOINED:
            if (quiet > m->timeout_ns) {
                m->nmembers = 0;
                drop(m, p, OS_MATCH_EV_TIMEOUT);
            } else if (ping) {
                match_send(p->id.b, M_PING, p->nonce, NULL, 0);
            }
            break;
        }
    }
    if (ping && m->mode == OS_MATCH_HOST)
        tell_members(m);
}

static Match *match_of(int id)
{
    return id >= 1 && id <= MATCHES && s_match[id - 1].used ? &s_match[id - 1] : NULL;
}

int os_match_create(int mode, int max_peers, uint32_t hello, uint32_t ping, int retries, uint32_t resend,
                    OsMatchHandler handler)
{
    int i;
    Match *m;
    if (mode != OS_MATCH_HOST && mode != OS_MATCH_CLIENT)
        return OS_NET_ERR_ARG;
    for (i = 0; i < MATCHES && s_match[i].used; i++)
        ;
    if (i == MATCHES)
        return OS_NET_ERR_BUSY;
    m = &s_match[i];
    memset(m, 0, sizeof *m);
    m->used = 1;
    m->mode = mode;
    m->max_peers = max_peers > MPEERS ? MPEERS : max_peers;
    m->retries = retries > 0 ? retries : 1;
    m->hello_ns = (hello > 100000u ? hello : 100000u) * 1000ull;
    m->resend_ns = (resend > 50000u ? resend : 50000u) * 1000ull;
    m->timeout_ns = (ping > 1000000u ? ping : 1000000u) * 1000ull * (uint64_t)m->retries;
    m->handler = handler;
    m->nonce = (uint16_t)(host_ticks_ns() >> 10);
    return i + 1;
}

int os_match_set_hello(int id, int len, const void *data)
{
    Match *m = match_of(id);
    if (!m)
        return OS_NET_ERR_ID;
    if (len < 0 || len > OS_MATCH_MAX_DATA || (len && !data))
        return OS_NET_ERR_ARG;
    if (len == m->hello_len && (!len || memcmp(m->hello, data, (size_t)len) == 0))
        return 0;
    if (len)
        memcpy(m->hello, data, (size_t)len);
    m->hello_len = len;
    m->next_hello = 0;                  /* the news goes out at once */
    return 0;
}

int os_match_start(int id, int len, const void *data)
{
    Match *m = match_of(id);
    int r;
    if (!m)
        return OS_NET_ERR_ID;
    if (s_state != OS_NET_CONNECTED)
        return OS_NET_ERR_NOT_CONNECTED;
    if ((r = os_match_set_hello(id, len, data)) < 0)
        return r;
    m->started = 1;
    m->next_hello = m->next_ping = 0;
    return 0;
}

int os_match_stop(int id)
{
    Match *m = match_of(id);
    int i;
    if (!m)
        return OS_NET_ERR_ID;
    if (!m->started)
        return 0;
    for (i = 0; i < PEERS * 2; i++) {   /* twice each: nothing repeats a goodbye */
        const Peer *p = &s_peers[i % PEERS];
        const MatchPeer *k = p->heard ? mp_find(m, p->id.b) : NULL;
        if (p->heard && (m->mode == OS_MATCH_HOST || (k && k->state != MP_SEEN)))
            match_send(p->id.b, M_BYE, 0, NULL, 0);
    }
    m->started = 0;
    m->nmembers = 0;
    memset(m->p, 0, sizeof m->p);
    return 0;
}

int os_match_delete(int id)
{
    Match *m = match_of(id);
    if (!m)
        return OS_NET_ERR_ID;
    os_match_stop(id);
    m->used = 0;
    return 0;
}

int os_match_select(int id, const uint8_t mac[6], int len, const void *data)
{
    Match *m = match_of(id);
    MatchPeer *p;
    int i, what;
    if (!m || !m->started)
        return OS_NET_ERR_ID;
    if (len < 0 || len > OS_MATCH_MAX_DATA || (len && !data))
        return OS_NET_ERR_ARG;
    p = mp_find(m, mac);
    if (!p || p->state == MP_DENIED)
        return OS_NET_ERR_NO_ENTRY;
    if (m->mode == OS_MATCH_HOST) {
        if (is_member(p))
            return 0;
        p->state = MP_ACCEPTING;
        what = M_ACCEPT;
    } else {
        for (i = 0; i < MPEERS; i++)
            if (m->p[i].state == MP_ASKING || m->p[i].state == MP_JOINED)
                return OS_NET_ERR_BUSY;
        p->state = MP_ASKING;
        p->nonce = ++m->nonce;
        what = M_JOIN;
    }
    p->tries = 0;
    p->heard = p->sent = host_ticks_ns();
    p->len = len;
    if (len)
        memcpy(p->data, data, (size_t)len);
    match_send(mac, what, p->nonce, p->data, p->len);
    return 0;
}

int os_match_cancel(int id, const uint8_t mac[6])
{
    Match *m = match_of(id);
    MatchPeer *p;
    if (!m || !m->started)
        return OS_NET_ERR_ID;
    p = mp_find(m, mac);
    if (!p || p->state == MP_SEEN || p->state == MP_DENIED)
        return OS_NET_ERR_NO_ENTRY;
    p->heard = host_ticks_ns();
    if (p->state == MP_ASKED) {
        p->state = MP_DENIED;
        match_send(mac, M_DENY, p->nonce, NULL, 0);
        return 0;
    }
    match_send(mac, M_CANCEL, p->nonce, NULL, 0);
    match_send(mac, M_CANCEL, p->nonce, NULL, 0);
    if (m->mode == OS_MATCH_HOST) {
        p->state = MP_FREE;
        tell_members(m);
    } else {
        p->state = MP_SEEN;
        m->nmembers = 0;
    }
    return 0;
}

int os_match_members(int id, OsNetId *out, int max)
{
    Match *m = match_of(id);
    OsNetId all[MPEERS + 1];
    int n = 0, i;
    if (!m)
        return OS_NET_ERR_ID;
    if (m->mode == OS_MATCH_HOST) {
        n = host_members(m, all);
    } else if (m->nmembers) {
        n = m->nmembers;
        memcpy(all, m->members, sizeof all[0] * (size_t)n);
    } else {
        all[n++] = s_id;
    }
    for (i = 0; out && i < n && i < max; i++)
        out[i] = all[i];
    return n;
}

/* ---- datagrams ---- */
static Socket *sock_of(int s) { return s >= 1 && s <= SOCKETS && s_socks[s - 1].open ? &s_socks[s - 1] : NULL; }

int os_net_open(uint16_t port)
{
    int i, s = -1;
    if (s_state != OS_NET_CONNECTED)
        return OS_NET_ERR_NOT_CONNECTED;
    for (i = 0; i < SOCKETS; i++) {
        if (s_socks[i].open && s_socks[i].port == port)
            return OS_NET_ERR_BUSY;
        if (!s_socks[i].open && s < 0)
            s = i;
    }
    if (s < 0 || !(s_socks[s].q = malloc(sizeof(Datagram) * WAITING)))
        return OS_NET_ERR_BUSY;
    s_socks[s].open = 1;
    s_socks[s].port = port;
    s_socks[s].head = s_socks[s].count = 0;
    return s + 1;
}

int os_net_close(int s)
{
    Socket *k = sock_of(s);
    if (!k)
        return OS_NET_ERR_ID;
    free(k->q);
    memset(k, 0, sizeof *k);
    return 0;
}

int os_net_send(int s, const uint8_t to[6], uint16_t port, const void *data, int len)
{
    uint8_t p[PACKET_MAX], *q;
    const Socket *k = sock_of(s);
    int i;
    if (!k)
        return OS_NET_ERR_ID;
    if (s_state != OS_NET_CONNECTED)
        return OS_NET_ERR_NOT_CONNECTED;
    if (len < 0 || len > OS_NET_MAX_DATA)
        return OS_NET_ERR_ARG;
    q = head(p, P_DATA);
    put16(q, k->port);
    put16(q + 2, port);
    memcpy(q + 4, data, (size_t)len);
    /* (to someone who has gone it is lost, like any datagram) */
    for (i = 0; i < PEERS; i++)
        if (s_peers[i].heard && (same_id(to, os_net_everyone.b) || same_id(to, s_peers[i].id.b)))
            host_udp_send(s_own, &s_peers[i].at, p, HEAD + 4 + len);
    return 0;
}

static void data_hears(const uint8_t *from, const uint8_t *q, int n)
{
    int i;
    if (n < 4 || n - 4 > OS_NET_MAX_DATA)
        return;
    for (i = 0; i < SOCKETS; i++) {
        Socket *s = &s_socks[i];
        Datagram *d;
        if (!s->open || s->port != get16(q + 2) || s->count == WAITING)
            continue;
        d = &s->q[(s->head + s->count++) % WAITING];
        memcpy(d->from.b, from, 6);
        d->port = (uint16_t)get16(q);
        d->len = n - 4;
        memcpy(d->data, q + 4, (size_t)d->len);
    }
}

/* ---- receiving ---- */
static void hears(const uint8_t *p, int n, const host_addr *at, uint64_t now)
{
    static const uint8_t bye[6] = { M_BYE };
    const uint8_t *from = p + 24;
    Peer *k;
    int i;
    if (n < HEAD || memcmp(p, k_magic, 4) != 0 || memcmp(p + 6, s_product, 10) != 0 || same_id(from, s_id.b))
        return;

    if (s_state == OS_NET_SCANNING) {
        if (p[4] != P_BEACON)
            return;
        for (i = 0; i < s_ngroups; i++)
            if (s_groups[i].channel == p[5] && memcmp(s_groups[i].name, p + 16, 7) == 0)
                return;
        if (s_ngroups < GROUPS) {
            OsNetGroup *g = &s_groups[s_ngroups++];
            memset(g, 0, sizeof *g);
            memcpy(g->name, p + 16, 7);
            g->channel = p[5];
            memcpy(g->id.b, from, 6);
        }
        return;
    }
    if (!os_net_busy())
        return;
    if (p[4] == P_QUERY) {
        uint8_t b[HEAD];
        head(b, P_BEACON);
        host_udp_send(s_own, at, b, HEAD);
        return;
    }
    if (p[5] != s_channel || memcmp(p + 16, s_group, 8) != 0)
        return;                         /* another group */

    k = peer_of(from);
    if (p[4] == P_LEFT) {
        if (k) {
            match_hears(from, bye, 6, now);
            k->heard = 0;
        }
        return;
    }
    if (!k) {
        for (i = 0; i < PEERS && s_peers[i].heard; i++)
            ;
        if (i == PEERS)
            return;
        k = &s_peers[i];
        memcpy(k->id.b, from, 6);
        s_beacon_next = 0;              /* it may not know us yet */
    }
    k->heard = now;
    k->at = *at;
    if (p[4] == P_DATA)
        data_hears(from, p + HEAD, n - HEAD);
    else if (p[4] == P_MATCH)
        match_hears(from, p + HEAD, n - HEAD, now);
}

static void receive(void)
{
    uint8_t p[PACKET_MAX + 1];
    host_addr at;
    uint64_t now = host_ticks_ns();
    int n, k;
    for (k = 0; k < 512 && s_own && (n = host_udp_recv(s_own, &at, p, sizeof p, 0)) >= 0; k++)
        hears(p, n, &at, now);
    for (k = 0; k < 512 && s_all && (n = host_udp_recv(s_all, &at, p, sizeof p, 0)) >= 0; k++)
        hears(p, n, &at, now);
}

int os_net_recv(int s, uint8_t from[6], uint16_t *port, void *data, int *len)
{
    Socket *k = sock_of(s);
    Datagram *d;
    int n;
    if (!k)
        return OS_NET_ERR_ID;
    if (!k->count)
        receive();
    if (!k->count) {
        *len = 0;
        return OS_NET_ERR_NO_DATA;
    }
    d = &k->q[k->head];
    k->head = (k->head + 1) % WAITING;
    k->count--;
    n = d->len < *len ? d->len : *len;
    memcpy(from, d->from.b, 6);
    if (port)
        *port = d->port;
    memcpy(data, d->data, (size_t)n);
    *len = n;
    return 0;
}

/* ---- groups ---- */
int os_net_init(const char *product, int channel, void (*handler)(int, int, void *), void *arg)
{
    const char *e = getenv("RR_NETPORT");
    int i;
    if (s_up)
        return OS_NET_ERR_BUSY;
    need_id();
    if (e && atoi(e) > 0 && atoi(e) < 65535 - NEAR_PORTS)
        s_base = (uint16_t)atoi(e);
    for (i = 1; i <= NEAR_PORTS && !s_own; i++)
        s_own = host_udp_open((uint16_t)(s_base + i), 0);
    if (!s_own)
        s_own = host_udp_open(0, 0);
    if (!s_own)
        return OS_NET_ERR_NO_NETWORK;
    s_all = host_udp_open(s_base, NET_GROUP);
    memset(s_product, 0, sizeof s_product);
    snprintf(s_product, sizeof s_product, "%s", product);
    s_channel = channel > 0 && channel < 256 ? channel : 11;
    s_handler = handler;
    s_arg = arg;
    s_state = OS_NET_DISCONNECTED;
    s_scan_end = s_connect_at = 0;
    s_ngroups = 0;
    s_ev_head = s_ev_count = 0;
    memset(s_group, 0, sizeof s_group);
    memset(s_peers, 0, sizeof s_peers);
    s_up = 1;
    return 0;
}

static void leave(void)
{
    int i;
    for (i = 1; i <= MATCHES; i++)
        os_match_stop(i);
    if (os_net_busy())
        send_near_and_far(P_LEFT);
    memset(s_peers, 0, sizeof s_peers);
    memset(s_group, 0, sizeof s_group);
    s_connect_at = s_scan_end = 0;
    s_state = OS_NET_DISCONNECTED;
}

void os_net_term(void)
{
    int i;
    if (!s_up)
        return;
    leave();
    for (i = 0; i < MATCHES; i++)
        s_match[i].used = 0;
    for (i = 1; i <= SOCKETS; i++)
        os_net_close(i);
    host_udp_close(s_own);
    host_udp_close(s_all);
    s_own = s_all = NULL;
    s_handler = NULL;
    s_ev_head = s_ev_count = 0;
    s_up = 0;
}

int os_net_scan(void)
{
    if (!s_up)
        return OS_NET_ERR_NO_NETWORK;
    if (s_state != OS_NET_DISCONNECTED || s_connect_at)
        return OS_NET_ERR_BUSY;
    s_state = OS_NET_SCANNING;
    s_ngroups = 0;
    s_scan_next = 0;
    s_scan_end = host_ticks_ns() + 500 * MS;
    return 0;
}

int os_net_groups(OsNetGroup *out, int max)
{
    int i;
    for (i = 0; out && i < s_ngroups && i < max; i++)
        out[i] = s_groups[i];
    return s_ngroups;
}

int os_net_connect(const char *name)
{
    if (!s_up)
        return OS_NET_ERR_NO_NETWORK;
    if (s_state != OS_NET_DISCONNECTED || s_connect_at)
        return OS_NET_ERR_BUSY;
    memset(s_group, 0, sizeof s_group);
    snprintf(s_group, sizeof s_group, "%s", name);
    memset(s_peers, 0, sizeof s_peers);
    s_beacon_next = 0;
    s_connect_at = host_ticks_ns() + 200 * MS;  /* by then those already there have answered */
    return 0;
}

int os_net_disconnect(void)
{
    if (!s_up)
        return OS_NET_ERR_NO_NETWORK;
    leave();
    push_event(-1, OS_NET_EV_DISCONNECTED, NULL, 0, NULL);
    return 0;
}

void os_net_poll(void)
{
    uint64_t now;
    int i;
    if (!s_up)
        return;
    receive();
    now = host_ticks_ns();
    if (s_state == OS_NET_SCANNING) {
        if (now >= s_scan_end) {
            s_state = OS_NET_DISCONNECTED;
            push_event(-1, OS_NET_EV_SCANNED, NULL, 0, NULL);
        } else if (now >= s_scan_next) {
            s_scan_next = now + 150 * MS;
            send_near_and_far(P_QUERY);
        }
    }
    if (os_net_busy()) {
        if (now >= s_beacon_next) {
            s_beacon_next = now + 500 * MS;
            send_near_and_far(P_BEACON);
        }
        for (i = 0; i < PEERS; i++)
            if (s_peers[i].heard && now > s_peers[i].heard + 30000 * MS)
                s_peers[i].heard = 0;
    }
    if (s_connect_at && now >= s_connect_at) {
        s_connect_at = 0;
        s_state = OS_NET_CONNECTED;
        push_event(-1, OS_NET_EV_CONNECTED, NULL, 0, NULL);
    }
    for (i = 0; i < MATCHES; i++)
        if (s_match[i].started)
            match_step(&s_match[i], now);
    deliver();
}
