/* net.c: datagrams to other machines on the local network.
 *
 * The program has a socket of its own, from which it sends everything, so the address a packet comes
 * from is the address its sender is reached at. A second socket hears what is sent to everybody, by
 * multicast and by broadcast, on a port that all programs of a machine share. Several programs on one
 * machine also find each other over the loopback, for which their own sockets take one of a few known
 * ports: that needs no network at all.
 *
 * Datagrams may be lost, come twice or in another order. Everything above that, who plays with whom and
 * what they tell each other, is in src/net.
 *
 * RR_NETLAG="ms jitter loss" makes the network a bad one, to try the game on: every packet that leaves
 * waits ms and up to jitter more, and loss of a hundred never arrive. */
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
static int        s_playing;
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

void os_net_playing(int on) { s_playing = on; }
int os_net_busy(void) { return s_own && s_playing; }

int os_net_open(void)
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
    return 0;
}

/* What RR_NETLAG kept back and is due now. */
static void send_held(void)
{
    uint64_t now = host_ticks_ns();
    for (int i = 0; s_held && i < HELD; i++)
        if (s_held[i].at && s_held[i].at <= now) {
            host_udp_send(s_own, &s_held[i].to, s_held[i].data, s_held[i].len);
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
}

int os_net_send(const OsNetAddr *to, const void *data, int len)
{
    host_addr a = { to->ip, to->port };
    if (!s_own || len < 0 || len > OS_NET_MAX_DATA)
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
    return host_udp_send(s_own, &a, data, len) == len ? 0 : -1;
}

void os_net_send_all(const void *data, int len)
{
    host_addr a = { NET_GROUP, s_base };
    if (!s_own || len < 0 || len > OS_NET_MAX_DATA)
        return;
    host_udp_send(s_own, &a, data, len);
    a.ip = 0xFFFFFFFFu;
    host_udp_send(s_own, &a, data, len);
    a.ip = 0x7F000001u;
    for (int i = 1; i <= NEAR_PORTS; i++) {
        a.port = (uint16_t)(s_base + i);
        if (a.port != host_udp_port(s_own))
            host_udp_send(s_own, &a, data, len);
    }
}

int os_net_recv(OsNetAddr *from, void *data, int cap)
{
    host_addr a;
    int n = -1;
    if (s_own)
        n = host_udp_recv(s_own, &a, data, cap, 0);
    if (n < 0 && s_all)
        n = host_udp_recv(s_all, &a, data, cap, 0);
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
