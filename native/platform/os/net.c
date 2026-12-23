/* net.c: datagrams to other machines on the local network, and to phones nearby.
 *
 * The program has a socket of its own, from which it sends everything, so the address a packet comes
 * from is the address its sender is reached at. A second socket hears what is sent to everybody, by
 * multicast and by broadcast, on a port that all programs of a machine share. Several programs on one
 * machine also find each other over the loopback, for which their own sockets take one of a few known
 * ports: that needs no network at all.
 *
 * Phones also reach each other with no network at all, by Bluetooth or directly by Wi-Fi (host/near). Such a link has
 * an address like any other machine: its number, which as an IPv4 address would be in 0.0.0.0/8, where no machine is,
 * and port 0.
 *
 * Datagrams may be lost, come twice or in another order. Everything above that, who plays with whom and
 * what they tell each other, is in src/net.
 *
 * RR_NETLAG="ms jitter loss" makes the network a bad one, to try the game on: every packet that leaves
 * waits ms and up to jitter more, and loss of a hundred never arrive. RR_NEAR=only sends nothing over the network, only
 * over the links between phones. */
#include <stdlib.h>
#include <time.h>

#include "host/host.h"
#include "os/os_int.h"

#define NET_GROUP   0xEFFF5253u         /* 239.255.82.83 */
#define NET_PORT    47682
#define NEAR_PORTS  8                   /* NET_PORT + 1 .. + 8: the programs' own sockets */

typedef struct Held {                   /* a packet that RR_NETLAG keeps back */
    uint64_t  at;                       /* 0: free */
    host_addr to;
    int       len;
    uint8_t   data[OS_NET_MAX_DATA];
} Held;
enum { HELD = 512 };

static host_sock *s_own, *s_all;
static uint16_t   s_base = NET_PORT;
static int        s_playing, s_host, s_near_only;
static int        s_lag, s_jitter, s_loss;
static Held      *s_held;

uint64_t os_net_id(void)
{
    static uint64_t id;
    uint64_t x;
    if (id)
        return id;
    /* (from the machine itself: two copies started alike must differ too) */
    x = host_ticks_ns() ^ (uint64_t)time(NULL) << 32 ^ (uint64_t)(uintptr_t)&x ^ (uint64_t)os_random_seed() << 16;
    x = (x ^ x >> 30) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ x >> 27) * 0x94D049BB133111EBull;
    id = (x ^ x >> 31) | 1u;
    return id;
}

double os_net_ms(void) { return (double)host_ticks_ns() / 1e6; }

#if HOST_MOBILE
_Static_assert((int)HOST_NEAR_MAX >= (int)OS_NET_MAX_DATA, "a packet fits a link");
int os_net_has_near(void) { return 1; }
static void near_set(int mode) { host_near_set(mode); }
int  os_net_direct_wanted(void) { return host_direct_wanted(); }
int  os_net_direct_invite(void *p, int cap) { return host_direct_invite(p, cap); }
void os_net_direct_join(const void *p, int n) { host_direct_join(p, n); }
#else
enum { HOST_NEAR_OFF, HOST_NEAR_HOST, HOST_NEAR_SEARCH, HOST_NEAR_KEEP };
int os_net_has_near(void) { return 0; }
static void near_set(int mode) { (void)mode; }
int  os_net_direct_wanted(void) { return 0; }
int  os_net_direct_invite(void *p, int cap) { (void)p; (void)cap; return 0; }
void os_net_direct_join(const void *p, int n) { (void)p; (void)n; }
#endif

void os_net_playing(int on) { s_playing = on; }

void os_net_settled(int on)
{
    if (s_own && !s_host)
        near_set(on ? HOST_NEAR_KEEP : HOST_NEAR_SEARCH);
}

int os_net_busy(void) { return s_own && s_playing; }

int os_net_open(int host)
{
    const char *e = getenv("RR_NETPORT");
    if (s_own)
        return 0;
    if (e && atoi(e) > 0 && atoi(e) < 65535 - NEAR_PORTS)
        s_base = (uint16_t)atoi(e);
    for (int i = 1; i <= NEAR_PORTS && !s_own; i++)
        s_own = host_udp_open((uint16_t)(s_base + i), 0);
    if (!s_own)
        s_own = host_udp_open(0, 0);
    if (!s_own)
        return -1;
    s_all = host_udp_open(s_base, NET_GROUP);
    if ((e = getenv("RR_NETLAG")) != NULL && sscanf(e, "%d %d %d", &s_lag, &s_jitter, &s_loss) >= 1)
        s_held = calloc(HELD, sizeof *s_held);
    s_near_only = (e = getenv("RR_NEAR")) != NULL && !strcmp(e, "only");
    s_host = host;
    near_set(host ? HOST_NEAR_HOST : HOST_NEAR_SEARCH);
    return 0;
}

static int send_now(const host_addr *to, const void *data, int len)
{
#if HOST_MOBILE
    if (to->ip >> 24 == 0)
        return host_near_send(to->ip, data, len);
#endif
    return s_near_only ? -1 : host_udp_send(s_own, to, data, len);
}

/* What RR_NETLAG kept back and is due now. */
static void send_held(void)
{
    uint64_t now = host_ticks_ns();
    for (int i = 0; s_held && i < HELD; i++)
        if (s_held[i].at && s_held[i].at <= now) {
            send_now(&s_held[i].to, s_held[i].data, s_held[i].len);
            s_held[i].at = 0;
        }
}

void os_net_close(void)
{
    if (!s_own)
        return;
    host_udp_close(s_own);
    if (s_all)
        host_udp_close(s_all);
    s_own = s_all = NULL;
    free(s_held);
    s_held = NULL;
    s_playing = 0;
    near_set(HOST_NEAR_OFF);
}

int os_net_send(const OsNetAddr *to, const void *data, int len)
{
    host_addr a = { to->ip, to->port };
    if (!s_own || len < 0 || len > OS_NET_MAX_DATA || !a.ip)
        return -1;
    if (s_held) {
        if (rand() % 100 < s_loss)
            return 0;
        for (int i = 0; i < HELD; i++)
            if (!s_held[i].at) {
                int ms = s_lag + (s_jitter > 0 ? rand() % (s_jitter + 1) : 0);
                s_held[i].at = host_ticks_ns() + (uint64_t)ms * 1000000u + 1;
                s_held[i].to = a;
                s_held[i].len = len;
                memcpy(s_held[i].data, data, (size_t)len);
                return 0;
            }
    }
    return send_now(&a, data, len) == len ? 0 : -1;
}

void os_net_send_all(const void *data, int len)
{
    host_addr a = { NET_GROUP, s_base };
    if (!s_own || len < 0 || len > OS_NET_MAX_DATA)
        return;
    send_now(&a, data, len);
    a.ip = 0xFFFFFFFFu;
    send_now(&a, data, len);
    a.ip = 0x7F000001u;
    for (int i = 1; i <= NEAR_PORTS; i++) {
        a.port = (uint16_t)(s_base + i);
        if (a.port != host_udp_port(s_own))
            send_now(&a, data, len);
    }
#if HOST_MOBILE
    host_near_send(HOST_NEAR_ALL, data, len);
#endif
}

int os_net_recv(OsNetAddr *from, void *data, int cap)
{
    host_addr a;
    int n = -1;
    if (s_own)
        n = host_udp_recv(s_own, &a, data, cap, 0);
    if (n < 0 && s_all)
        n = host_udp_recv(s_all, &a, data, cap, 0);
#if HOST_MOBILE
    if (n < 0 && s_own) {
        a.port = 0;
        n = host_near_recv(&a.ip, data, cap);
    }
#endif
    if (n >= 0) {
        from->ip = a.ip;
        from->port = a.port;
    }
    return n;
}

void os_net_poll(void)
{
    if (s_own)
        send_held();
}
