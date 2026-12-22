/* conv_threads.c: a job in numbered pieces, shared out among the processors. Build time only. */
#include "conv_media.h"

#include <pthread.h>
#include <stdatomic.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#endif

typedef struct Job {
    void (*piece)(void *ctx, int i);
    void *ctx;
    int n;
    atomic_int next;
} Job;

static void *work(void *arg)
{
    Job *j = arg;
    int i;

    while ((i = atomic_fetch_add(&j->next, 1)) < j->n)
        j->piece(j->ctx, i);
    return NULL;
}

static int processors(void)
{
#if defined(_WIN32)
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return (int)info.dwNumberOfProcessors;
#else
    return (int)sysconf(_SC_NPROCESSORS_ONLN);
#endif
}

void media_share_out(void (*piece)(void *ctx, int i), void *ctx, int n)
{
    enum { MOST = 32 };
    Job j = { piece, ctx, n, 0 };
    pthread_t thread[MOST];
    int threads = 0, want = processors();

    want = want > MOST ? MOST : want;
    while (threads < want - 1 && threads + 1 < n && pthread_create(&thread[threads], NULL, work, &j) == 0)
        threads++;
    work(&j);
    while (threads)
        pthread_join(thread[--threads], NULL);
}
