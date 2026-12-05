/* The PSP thread layer as the game's libstdc++ was built with it: a mutex is one int, the
   interrupt state saved by sceKernelCpuSuspendIntr and restored on unlock (what eh_alloc.o and
   the pool allocator's lock do in retail). The toolchain's own gthr-default.h has a 16-byte
   semaphore mutex, which moves every member after a mutex (basic_filebuf's file is at +100 in
   retail, +112 with that header). Including this first takes the header's include guard. */

#ifndef _GLIBCPP_GCC_GTHR_PSP_H
#define _GLIBCPP_GCC_GTHR_PSP_H

extern "C" int sceKernelCpuSuspendIntr(void);
extern "C" int sceKernelCpuResumeIntr(int);

#define __GTHREADS 1

typedef int __gthread_key_t;
typedef char __gthread_once_t;
typedef struct __gthread_mutex {
    int state; /* interrupt state saved while the lock is held */
} __gthread_mutex_t;

#define __GTHREAD_ONCE_INIT 0
#define __GTHREAD_MUTEX_INIT { 0 }

static inline int __gthread_once(__gthread_once_t *, void (*func)(void))
{
    (*func)();
    return 0;
}

static inline int __gthread_key_create(__gthread_key_t *, void (*)(void *)) { return -1; }
static inline int __gthread_key_dtor(__gthread_key_t, void *) { return -1; }
static inline int __gthread_key_delete(__gthread_key_t) { return -1; }
static inline void *__gthread_getspecific(__gthread_key_t) { return 0; }
static inline int __gthread_setspecific(__gthread_key_t, const void *) { return -1; }

static inline int __gthread_mutex_lock(__gthread_mutex_t *mutex)
{
    mutex->state = sceKernelCpuSuspendIntr();
    return 0;
}

static inline int __gthread_mutex_unlock(__gthread_mutex_t *mutex)
{
    sceKernelCpuResumeIntr(mutex->state);
    return 0;
}

#endif
