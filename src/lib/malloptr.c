/* newlib libc/stdlib/mallocr.c (1.12): _mallopt_r. */
#include "MallocrDefs.h"

/* @implements 0x12e188 us _mallopt_r
   WHAT IT DOES: Sets an allocator tuning parameter.
   HOW: under the malloc lock, stores the trim threshold or top pad; the mmap parameters only accept the values that mean no mmap.
   WAITS: no
   entry: reent_ptr, param_number (M_*), value; exit: 1 if accepted, else 0 */
int _mallopt_r(struct _reent *reent_ptr, int param_number, int value)
{
    MALLOC_LOCK;
    switch (param_number) {
    case M_TRIM_THRESHOLD:
        trim_threshold = value;
        MALLOC_UNLOCK;
        return 1;
    case M_TOP_PAD:
        top_pad = value;
        MALLOC_UNLOCK;
        return 1;
    case M_MMAP_THRESHOLD:
        MALLOC_UNLOCK;
        return 1;
    case M_MMAP_MAX:
        MALLOC_UNLOCK;
        return value == 0;
    default:
        MALLOC_UNLOCK;
        return 0;
    }
}
