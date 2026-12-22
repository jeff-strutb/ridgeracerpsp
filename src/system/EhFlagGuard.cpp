/* libsupc++ 3.3.3 eh_globals.cc (retail 0x1525d0 to 0x15267c, object 409): the exception globals
   of the running thread. The PSP's thread layer has no thread keys, so use_thread_key drops from
   -1 to 0 on first use and every caller gets the one static object. */

#include "../lib/gthr-psp151.h"
#include "../lib/unwind-cxx.h"
#include <cstdlib>

using namespace __cxxabiv1;

// Single-threaded fallback buffer.
extern __cxa_eh_globals globals_static;

static __gthread_key_t globals_key;
extern int use_thread_key;

extern "C" {

/* EhFlagClear.cpp has it, with the key's destructor. */
void get_globals_init(void);

/* @implements 0x1525d0 us get_globals_init_once
   WHAT IT DOES: makes the thread key once; when that fails the static object is used. */
void get_globals_init_once(void)
{
    static __gthread_once_t once = __GTHREAD_ONCE_INIT;
    if (__gthread_once(&once, get_globals_init) != 0 || use_thread_key < 0)
        use_thread_key = 0;
}

/* @implements 0x1525fc us __cxa_get_globals_fast
   WHAT IT DOES: the exception globals of this thread, once they are known to be set up. */
__cxa_eh_globals *__cxa_get_globals_fast()
{
    if (use_thread_key)
        return static_cast<__cxa_eh_globals *>(__gthread_getspecific(globals_key));
    else
        return &globals_static;
}

/* @implements 0x15261c us __cxa_get_globals
   WHAT IT DOES: the exception globals of this thread, set up on first use. */
__cxa_eh_globals *__cxa_get_globals()
{
    __cxa_eh_globals *g;

    if (use_thread_key == 0)
        return &globals_static;

    if (use_thread_key < 0) {
        get_globals_init_once();

        // Make sure use_thread_key got initialized.
        if (use_thread_key == 0)
            return &globals_static;
    }

    g = static_cast<__cxa_eh_globals *>(__gthread_getspecific(globals_key));
    if (!g) {
        if ((g = static_cast<__cxa_eh_globals *>(std::malloc(sizeof(__cxa_eh_globals)))) == 0
            || __gthread_setspecific(globals_key, (void *)g) != 0)
            std::terminate();
        g->caughtExceptions = 0;
        g->uncaughtExceptions = 0;
    }

    return g;
}
}
