/* libsupc++ 3.3.3 eh_alloc.cc: allocation of the exception object. It mallocs room for the
   exception header and the object and falls back to a 32 x 512 byte emergency pool when malloc
   fails; the pool bitmap is guarded by the PSP library's interrupt-suspend lock. */

#include "unwind-cxx.h"

extern "C" void *malloc(unsigned);
extern "C" void free(void *);
extern "C" void *memset(void *, int, unsigned);
extern "C" int sceKernelCpuSuspendIntr(void);
extern "C" int sceKernelCpuResumeIntr(int);

using namespace __cxxabiv1;

typedef unsigned int bitmask_type;

static const std::size_t EMERGENCY_OBJ_SIZE = 512;
static const std::size_t EMERGENCY_OBJ_COUNT = 32;

static char emergency_buffer[EMERGENCY_OBJ_COUNT][EMERGENCY_OBJ_SIZE] __attribute__((aligned));
static bitmask_type emergency_used;
static int emergency_mutex;

/* @implements 0x1521e4 us __cxa_allocate_exception */
extern "C" void *__cxa_allocate_exception(std::size_t thrown_size)
{
    void *ret;

    thrown_size += sizeof(__cxa_exception);
    ret = malloc(thrown_size);
    if (!ret) {
        emergency_mutex = sceKernelCpuSuspendIntr();

        bitmask_type used = emergency_used;
        unsigned int which = 0;

        if (thrown_size > EMERGENCY_OBJ_SIZE)
            goto failed;
        while (used & 1) {
            used >>= 1;
            if (++which >= EMERGENCY_OBJ_COUNT)
                goto failed;
        }

        emergency_used |= (bitmask_type)1 << which;
        ret = &emergency_buffer[which][0];

    failed:;
        sceKernelCpuResumeIntr(emergency_mutex);
        if (!ret)
            std::terminate();
    }

    memset(ret, 0, sizeof(__cxa_exception));
    return (void *)((char *)ret + sizeof(__cxa_exception));
}

/* @implements 0x1522b8 us __cxa_free_exception */
extern "C" void __cxa_free_exception(void *vptr)
{
    char *ptr = (char *)vptr;
    if (ptr >= &emergency_buffer[0][0]
        && ptr < &emergency_buffer[0][0] + sizeof(emergency_buffer)) {
        const unsigned int which = (unsigned)(ptr - &emergency_buffer[0][0]) / EMERGENCY_OBJ_SIZE;

        emergency_mutex = sceKernelCpuSuspendIntr();
        emergency_used &= ~((bitmask_type)1 << which);
        sceKernelCpuResumeIntr(emergency_mutex);
    } else
        free(ptr - sizeof(__cxa_exception));
}
