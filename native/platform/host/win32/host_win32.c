/* host_win32.c: time, threads, files and network on Windows: what host_posix.c is on macOS and
 * Linux. Names are UTF-8 and go to the system's wide functions. */
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>

#include "host/host.h"

#define WPATH 1100
static const WCHAR *wide(const char *s, WCHAR out[WPATH])
{
    if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, out, WPATH))
        out[0] = 0;
    return out;
}

/* ---- time ---- */
uint64_t host_ticks_ns(void)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER c;
    if (!f.QuadPart)
        QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (uint64_t)(c.QuadPart / f.QuadPart) * 1000000000u +
           (uint64_t)(c.QuadPart % f.QuadPart) * 1000000000u / (uint64_t)f.QuadPart;
}

/* Sleep keeps to the system's timer, 15.6 ms a tick unless some program asks for finer. A
   high-resolution waitable timer (Windows 10 1803 on) keeps to the request; each thread has its
   own. */
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
void host_sleep_ns(uint64_t ns)
{
    static __thread HANDLE t;
    static __thread int tried;
    LARGE_INTEGER due;
    if (!tried) {
        tried = 1;
        t = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    }
    due.QuadPart = -(LONGLONG)(ns / 100);       /* relative, in 100 ns */
    if (t && due.QuadPart && SetWaitableTimer(t, &due, 0, NULL, NULL, FALSE)) {
        WaitForSingleObject(t, INFINITE);
        return;
    }
    Sleep((DWORD)(ns / 1000000u));
}

void host_sleep_ms(uint32_t ms) { host_sleep_ns((uint64_t)ms * 1000000u); }

/* ---- threads ---- */
struct host_mutex  { CRITICAL_SECTION cs; };    /* recursive by nature */
struct host_cond   { CONDITION_VARIABLE cv; };
struct host_thread { HANDLE h; void *(*fn)(void *); void *arg; };

host_mutex *host_mutex_new(void)
{
    host_mutex *m = calloc(1, sizeof *m);
    if (m)
        InitializeCriticalSection(&m->cs);
    return m;
}

void host_mutex_lock(host_mutex *m)   { EnterCriticalSection(&m->cs); }
void host_mutex_unlock(host_mutex *m) { LeaveCriticalSection(&m->cs); }

void host_mutex_free(host_mutex *m)
{
    if (m) {
        DeleteCriticalSection(&m->cs);
        free(m);
    }
}

host_cond *host_cond_new(void)
{
    host_cond *c = calloc(1, sizeof *c);
    if (c)
        InitializeConditionVariable(&c->cv);
    return c;
}

int host_cond_wait(host_cond *c, host_mutex *m, uint32_t timeout_ms)
{
    if (SleepConditionVariableCS(&c->cv, &m->cs, timeout_ms == 0xFFFFFFFFu ? INFINITE : timeout_ms))
        return 0;
    return GetLastError() == ERROR_TIMEOUT;
}

void host_cond_broadcast(host_cond *c) { WakeAllConditionVariable(&c->cv); }
void host_cond_free(host_cond *c) { free(c); }

static DWORD WINAPI thread_main(LPVOID p)
{
    host_thread *t = p;
    t->fn(t->arg);
    return 0;
}

host_thread *host_thread_start(void *(*fn)(void *), void *arg)
{
    host_thread *t = calloc(1, sizeof *t);
    if (!t)
        return NULL;
    t->fn = fn;
    t->arg = arg;
    t->h = CreateThread(NULL, 0, thread_main, t, 0, NULL);
    if (!t->h) {
        free(t);
        return NULL;
    }
    return t;
}

void host_thread_join(host_thread *t)
{
    if (t) {
        WaitForSingleObject(t->h, INFINITE);
        CloseHandle(t->h);
        free(t);
    }
}

void host_thread_interactive(void) { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL); }

/* ---- files ---- */
struct host_dir {
    HANDLE           h;
    WIN32_FIND_DATAW fd;
    int              first;
    char             name[MAX_PATH * 3];
};

host_dir *host_dir_open(const char *path)
{
    char pat[1100];
    WCHAR w[WPATH];
    host_dir *d = calloc(1, sizeof *d);
    if (!d)
        return NULL;
    snprintf(pat, sizeof pat, "%s\\*", path);
    d->h = FindFirstFileW(wide(pat, w), &d->fd);
    if (d->h == INVALID_HANDLE_VALUE) {
        free(d);
        return NULL;
    }
    d->first = 1;
    return d;
}

const char *host_dir_next(host_dir *d, int *is_dir, uint64_t *size)
{
    if (!d->first && !FindNextFileW(d->h, &d->fd))
        return NULL;
    d->first = 0;
    if (is_dir)
        *is_dir = (d->fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    if (size)
        *size = (uint64_t)d->fd.nFileSizeHigh << 32 | d->fd.nFileSizeLow;
    WideCharToMultiByte(CP_UTF8, 0, d->fd.cFileName, -1, d->name, sizeof d->name, NULL, NULL);
    return d->name;
}

void host_dir_close(host_dir *d)
{
    if (d) {
        FindClose(d->h);
        free(d);
    }
}

static int is_dir(const char *p)
{
    WCHAR w[WPATH];
    DWORD a = GetFileAttributesW(wide(p, w));
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

int host_mkdir(const char *path)
{
    char b[1024], *s;
    WCHAR w[WPATH];
    snprintf(b, sizeof b, "%s", path);
    for (s = b + 1; b[0] && *s; s++)
        if (*s == '\\' || *s == '/') {
            char c = *s;
            *s = 0;
            CreateDirectoryW(wide(b, w), NULL);
            *s = c;
        }
    CreateDirectoryW(wide(b, w), NULL);
    return is_dir(b);
}

int host_remove(const char *path)
{
    WCHAR w[WPATH];
    return is_dir(path) ? RemoveDirectoryW(wide(path, w)) != 0 : DeleteFileW(wide(path, w)) != 0;
}

FILE *host_fopen(const char *path, const char *mode)
{
    WCHAR w[WPATH], m[16];
    MultiByteToWideChar(CP_UTF8, 0, mode, -1, m, 16);
    return _wfopen(wide(path, w), m);
}

int host_write_file(const char *path, const void *data, size_t n)
{
    char tmp[1100];
    WCHAR wt[WPATH], wp[WPATH];
    const char *p = data;
    HANDLE h;
    DWORD err = 0;
    snprintf(tmp, sizeof tmp, "%s.new", path);
    h = CreateFileW(wide(tmp, wt), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_DISK_FULL ? -1 : 0;
    while (n && !err) {
        DWORD k = 0;
        if (!WriteFile(h, p, n > 0x1000000 ? 0x1000000 : (DWORD)n, &k, NULL))
            err = GetLastError();
        else if (!k)
            err = ERROR_DISK_FULL;
        p += k;
        n -= k;
    }
    if (!err && !FlushFileBuffers(h))
        err = GetLastError();
    CloseHandle(h);
    if (!err && !MoveFileExW(wt, wide(path, wp), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        err = GetLastError();
    if (err) {
        DeleteFileW(wt);
        return err == ERROR_DISK_FULL || err == ERROR_HANDLE_DISK_FULL ? -1 : 0;
    }
    return 1;
}

int64_t host_free_bytes(const char *path)
{
    WCHAR w[WPATH];
    ULARGE_INTEGER avail;
    if (!GetDiskFreeSpaceExW(wide(path, w), &avail, NULL, NULL))
        return -1;
    return (int64_t)avail.QuadPart;
}

const char *host_user_name(void)
{
    static char name[256];
    if (!name[0]) {
        WCHAR w[128];
        DWORD n = GetEnvironmentVariableW(L"USERNAME", w, 128);
        if (n && n < 128)
            WideCharToMultiByte(CP_UTF8, 0, w, -1, name, sizeof name, NULL, NULL);
    }
    return name;
}

/* ---- network ---- */
struct host_sock { SOCKET s; };

static int net_init(void)
{
    static int done, ok;
    if (!done) {
        WSADATA w;
        done = 1;
        ok = WSAStartup(MAKEWORD(2, 2), &w) == 0;
    }
    return ok;
}

#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif

/* As in host_posix.c: on each network with neighbours, since the default one can be a VPN's or a virtual machine's.
   Joins the group there (p NULL), or sends to everybody there. -1: there is none. */
static int each_network(SOCKET s, uint32_t group, uint16_t port, const void *p, int n)
{
    INTERFACE_INFO list[32];
    DWORD got = 0;
    int done = -1;
    if (WSAIoctl(s, SIO_GET_INTERFACE_LIST, NULL, 0, list, sizeof list, &got, NULL, NULL) != 0)
        return -1;
    for (DWORD i = 0; i < got / sizeof list[0]; i++) {
        const u_long want = IFF_UP | IFF_BROADCAST;
        struct in_addr at = list[i].iiAddress.AddressIn.sin_addr;
        struct sockaddr_in a;
        if ((list[i].iiFlags & want) != want || (list[i].iiFlags & (IFF_LOOPBACK | IFF_POINTTOPOINT)))
            continue;
        if (!p) {
            struct ip_mreq m;
            m.imr_multiaddr.s_addr = htonl(group);
            m.imr_interface = at;
            if (setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP, (const char *)&m, sizeof m) == 0)
                done = 0;
            continue;
        }
        memset(&a, 0, sizeof a);
        a.sin_family = AF_INET;
        a.sin_port = htons(port);
        a.sin_addr.s_addr = htonl(group);
        if (group != 0xFFFFFFFFu)
            setsockopt(s, IPPROTO_IP, IP_MULTICAST_IF, (const char *)&at, sizeof at);
        else
            a.sin_addr.s_addr = at.s_addr | ~list[i].iiNetmask.AddressIn.sin_addr.s_addr;
        if (sendto(s, (const char *)p, n, 0, (struct sockaddr *)&a, sizeof a) == n)
            done = n;
    }
    return done;
}

host_sock *host_udp_open(uint16_t port, uint32_t group)
{
    struct sockaddr_in a;
    host_sock *h;
    SOCKET s;
    BOOL one = TRUE, no = FALSE;
    u_long nb = 1;
    DWORD got, loop = 1, ttl = 1;
    if (!net_init())
        return NULL;
    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET)
        return NULL;
    if (group)          /* several copies on one machine share the group's port */
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    else                /* and only one has this port, whoever asks */
        setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&one, sizeof one);
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char *)&one, sizeof one);
    ioctlsocket(s, FIONBIO, &nb);
    /* a datagram to a copy that has gone must not make the next receive fail */
    WSAIoctl(s, SIO_UDP_CONNRESET, &no, sizeof no, NULL, 0, &got, NULL, NULL);
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(s, (struct sockaddr *)&a, sizeof a) != 0) {
        closesocket(s);
        return NULL;
    }
    setsockopt(s, IPPROTO_IP, IP_MULTICAST_LOOP, (const char *)&loop, sizeof loop);
    setsockopt(s, IPPROTO_IP, IP_MULTICAST_TTL, (const char *)&ttl, sizeof ttl);
    if (group) {
        struct ip_mreq m;
        m.imr_multiaddr.s_addr = htonl(group);
        m.imr_interface.s_addr = htonl(INADDR_ANY);
        if (each_network(s, group, 0, NULL, 0) < 0)
            setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP, (const char *)&m, sizeof m);
    }
    if (!(h = calloc(1, sizeof *h))) {
        closesocket(s);
        return NULL;
    }
    h->s = s;
    return h;
}

uint16_t host_udp_port(host_sock *h)
{
    struct sockaddr_in a;
    int n = sizeof a;
    if (getsockname(h->s, (struct sockaddr *)&a, &n) != 0)
        return 0;
    return ntohs(a.sin_port);
}

int host_udp_send(host_sock *h, const host_addr *to, const void *p, int n)
{
    struct sockaddr_in a;
    if (to->ip == 0xFFFFFFFFu || to->ip >> 28 == 0xE) {
        int k = each_network(h->s, to->ip, to->port, p, n);
        if (k >= 0)
            return k;
    }
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(to->port);
    a.sin_addr.s_addr = htonl(to->ip);
    return sendto(h->s, (const char *)p, n, 0, (struct sockaddr *)&a, sizeof a);
}

int host_udp_recv(host_sock *h, host_addr *from, void *p, int cap, uint32_t wait_ms)
{
    struct sockaddr_in a;
    int al = sizeof a, n;
    if (wait_ms) {
        WSAPOLLFD pf;
        pf.fd = h->s;
        pf.events = POLLRDNORM;
        pf.revents = 0;
        if (WSAPoll(&pf, 1, (INT)wait_ms) <= 0)
            return -1;
    }
    n = recvfrom(h->s, (char *)p, cap, 0, (struct sockaddr *)&a, &al);
    if (n < 0)
        return -1;
    if (from) {
        from->ip = ntohl(a.sin_addr.s_addr);
        from->port = ntohs(a.sin_port);
    }
    return n;
}

void host_udp_close(host_sock *h)
{
    if (h) {
        closesocket(h->s);
        free(h);
    }
}
