/* newlib libc/stdlib/mallocr.c (1.12): __malloc_update_mallinfo and _mallinfo_r (mallinfor.o). */
#include "MallocrDefs.h"

/* @implements 0x12e018 us __malloc_update_mallinfo
   WHAT IT DOES: Refreshes the free-space counters of the allocator statistics.
   HOW: starts from the top chunk, adds every chunk of every bin, and fills ordblks, uordblks, fordblks and keepcost.
   WAITS: no
   entry: none; exit: current_mallinfo updated */
void __malloc_update_mallinfo(void)
{
    int i;
    mbinptr b;
    mchunkptr p;
    INTERNAL_SIZE_T avail = chunksize(top);
    int navail = ((long)(avail) >= (long)MINSIZE) ? 1 : 0;

    for (i = 1; i < NAV; ++i) {
        b = bin_at(i);
        for (p = last(b); p != b; p = p->bk) {
            avail += chunksize(p);
            navail++;
        }
    }

    current_mallinfo.ordblks = navail;
    current_mallinfo.uordblks = sbrked_mem - avail;
    current_mallinfo.fordblks = avail;
    current_mallinfo.keepcost = chunksize(top);
}

/* @implements 0x12e0ac us _mallinfo_r
   WHAT IT DOES: Returns a copy of the allocator statistics.
   HOW: under the malloc lock, refreshes the counters and copies the struct.
   WAITS: no
   entry: hidden result pointer, reent_ptr; exit: struct mallinfo */
struct mallinfo _mallinfo_r(struct _reent *reent_ptr)
{
    struct mallinfo mi;

    MALLOC_LOCK;
    __malloc_update_mallinfo();
    mi = current_mallinfo;
    MALLOC_UNLOCK;
    return mi;
}
