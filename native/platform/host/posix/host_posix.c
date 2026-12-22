/* host_posix.c: time, threads, files and network for POSIX systems (macOS, Linux). */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <pwd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>

#include "host/host.h"

/* ---- time ---- */
uint64_t host_ticks_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
}

void host_sleep_ns(uint64_t ns)
{
    struct timespec ts;
    ts.tv_sec = (time_t)(ns / 1000000000u);
    ts.tv_nsec = (long)(ns % 1000000000u);
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR)
        ;
}

void host_sleep_ms(uint32_t ms) { host_sleep_ns((uint64_t)ms * 1000000u); }

/* ---- threads ---- */
struct host_mutex  { pthread_mutex_t m; };
struct host_cond   { pthread_cond_t c; };
struct host_thread { pthread_t t; };

host_mutex *host_mutex_new(void)
{
    host_mutex *m = calloc(1, sizeof *m);
    pthread_mutexattr_t a;
    if (!m)
        return NULL;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&m->m, &a);
    pthread_mutexattr_destroy(&a);
    return m;
}

void host_mutex_lock(host_mutex *m)   { pthread_mutex_lock(&m->m); }
void host_mutex_unlock(host_mutex *m) { pthread_mutex_unlock(&m->m); }

void host_mutex_free(host_mutex *m)
{
    if (m) {
        pthread_mutex_destroy(&m->m);
        free(m);
    }
}

host_cond *host_cond_new(void)
{
    host_cond *c = calloc(1, sizeof *c);
    if (c)
        pthread_cond_init(&c->c, NULL);
    return c;
}

int host_cond_wait(host_cond *c, host_mutex *m, uint32_t timeout_ms)
{
    struct timespec ts;
    if (timeout_ms == 0xFFFFFFFFu) {
        pthread_cond_wait(&c->c, &m->m);
        return 0;
    }
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += timeout_ms / 1000;
    ts.tv_nsec += (long)(timeout_ms % 1000) * 1000000L;
    if (ts.tv_nsec >= 1000000000L) {
        ts.tv_sec++;
        ts.tv_nsec -= 1000000000L;
    }
    return pthread_cond_timedwait(&c->c, &m->m, &ts) == ETIMEDOUT;
}

void host_cond_broadcast(host_cond *c) { pthread_cond_broadcast(&c->c); }

void host_cond_free(host_cond *c)
{
    if (c) {
        pthread_cond_destroy(&c->c);
        free(c);
    }
}

host_thread *host_thread_start(void *(*fn)(void *), void *arg)
{
    host_thread *t = calloc(1, sizeof *t);
    if (t && pthread_create(&t->t, NULL, fn, arg) != 0) {
        free(t);
        return NULL;
    }
    return t;
}

void host_thread_join(host_thread *t)
{
    if (t) {
        pthread_join(t->t, NULL);
        free(t);
    }
}

void host_thread_interactive(void)
{
#ifdef __APPLE__
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif
}

/* ---- files ---- */
struct host_dir { DIR *d; char path[1024]; };

host_dir *host_dir_open(const char *path)
{
    DIR *d = opendir(path);
    host_dir *h;
    if (!d)
        return NULL;
    if (!(h = calloc(1, sizeof *h))) {
        closedir(d);
        return NULL;
    }
    h->d = d;
    snprintf(h->path, sizeof h->path, "%s", path);
    return h;
}

const char *host_dir_next(host_dir *h, int *is_dir, uint64_t *size)
{
    struct dirent *e;
    struct stat st;
    char full[2048];
    while ((e = readdir(h->d)) != NULL) {
        snprintf(full, sizeof full, "%s/%s", h->path, e->d_name);
        if (stat(full, &st) != 0)
            continue;
        if (is_dir)
            *is_dir = S_ISDIR(st.st_mode);
        if (size)
            *size = (uint64_t)st.st_size;
        return e->d_name;
    }
    return NULL;
}

void host_dir_close(host_dir *h)
{
    if (h) {
        closedir(h->d);
        free(h);
    }
}

int host_mkdir(const char *path)
{
    char b[1024], *s;
    struct stat st;
    snprintf(b, sizeof b, "%s", path);
    for (s = b + 1; b[0] && *s; s++)
        if (*s == '/') {
            *s = 0;
            mkdir(b, 0755);
            *s = '/';
        }
    mkdir(b, 0755);
    return stat(b, &st) == 0 && S_ISDIR(st.st_mode);
}

int host_remove(const char *path) { return remove(path) == 0; }
FILE *host_fopen(const char *path, const char *mode) { return fopen(path, mode); }

int host_write_file(const char *path, const void *data, size_t n)
{
    char tmp[1100];
    const char *p = data;
    size_t at = 0;
    int fd, err = 0;
    snprintf(tmp, sizeof tmp, "%s.new", path);
    fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
        return errno == ENOSPC || errno == EDQUOT ? -1 : 0;
    while (at < n && !err) {
        ssize_t k = write(fd, p + at, n - at);
        if (k > 0)
            at += (size_t)k;
        else if (k < 0 && errno != EINTR)
            err = errno;
    }
    if (!err && fsync(fd) != 0)
        err = errno;
    if (close(fd) != 0 && !err)
        err = errno;
    if (!err && rename(tmp, path) != 0)
        err = errno;
    if (err) {
        unlink(tmp);
        return err == ENOSPC || err == EDQUOT ? -1 : 0;
    }
    return 1;
}

int64_t host_free_bytes(const char *path)
{
    struct statvfs v;
    if (statvfs(path, &v) != 0)
        return -1;
    return (int64_t)v.f_bavail * (int64_t)v.f_frsize;
}

const char *host_user_name(void)
{
    const char *e = getenv("USER");
    struct passwd *pw;
    if (e && e[0])
        return e;
    pw = getpwuid(getuid());
    return pw && pw->pw_name ? pw->pw_name : "";
}

/* ---- network ---- */
struct host_sock { int fd; };

host_sock *host_udp_open(uint16_t port, uint32_t group)
{
    struct sockaddr_in a;
    host_sock *s;
    int fd = socket(AF_INET, SOCK_DGRAM, 0), one = 1;
    if (fd < 0)
        return NULL;
    fcntl(fd, F_SETFD, FD_CLOEXEC);
    if (group) {
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
#ifdef SO_REUSEPORT
        setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &one, sizeof one);
#endif
    }
    setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &one, sizeof one);
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(fd, (struct sockaddr *)&a, sizeof a) != 0) {
        close(fd);
        return NULL;
    }
    {
        unsigned char loop = 1, ttl = 1;        /* (the sender's settings, group or not) */
        setsockopt(fd, IPPROTO_IP, IP_MULTICAST_LOOP, &loop, sizeof loop);
        setsockopt(fd, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof ttl);
    }
    if (group) {
        struct ip_mreq m;
        m.imr_multiaddr.s_addr = htonl(group);
        m.imr_interface.s_addr = htonl(INADDR_ANY);
        setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &m, sizeof m);
    }
    if (!(s = calloc(1, sizeof *s))) {
        close(fd);
        return NULL;
    }
    s->fd = fd;
    return s;
}

uint16_t host_udp_port(host_sock *s)
{
    struct sockaddr_in a;
    socklen_t n = sizeof a;
    if (getsockname(s->fd, (struct sockaddr *)&a, &n) != 0)
        return 0;
    return ntohs(a.sin_port);
}

int host_udp_send(host_sock *s, const host_addr *to, const void *p, int n)
{
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(to->port);
    a.sin_addr.s_addr = htonl(to->ip);
    return (int)sendto(s->fd, p, (size_t)n, MSG_DONTWAIT, (struct sockaddr *)&a, sizeof a);
}

int host_udp_recv(host_sock *s, host_addr *from, void *p, int cap, uint32_t wait_ms)
{
    struct sockaddr_in a;
    socklen_t al = sizeof a;
    ssize_t n;
    if (wait_ms) {
        struct pollfd pf;
        pf.fd = s->fd;
        pf.events = POLLIN;
        if (poll(&pf, 1, (int)wait_ms) <= 0)
            return -1;
    }
    n = recvfrom(s->fd, p, (size_t)cap, MSG_DONTWAIT, (struct sockaddr *)&a, &al);
    if (n < 0)
        return -1;
    if (from) {
        from->ip = ntohl(a.sin_addr.s_addr);
        from->port = ntohs(a.sin_port);
    }
    return (int)n;
}

void host_udp_close(host_sock *s)
{
    if (s) {
        close(s->fd);
        free(s);
    }
}
