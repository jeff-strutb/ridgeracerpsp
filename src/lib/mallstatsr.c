/* newlib libc/stdlib/mallocr.c (1.12): _malloc_stats_r. */
#include <stdio.h>
#include <reent.h>
#include "MallocrDefs.h"

int fiprintf(FILE *, const char *, ...);

/* @implements 0x12e23c us _malloc_stats_r
   WHAT IT DOES: Prints the allocator statistics to the reent's stderr.
   HOW: under the malloc lock, refreshes and copies the counters, then prints max system, system and in-use bytes.
   WAITS: no
   entry: reent_ptr; exit: none */
void _malloc_stats_r(struct _reent *reent_ptr)
{
    unsigned long local_max_total_mem;
    int local_sbrked_mem;
    struct mallinfo local_mallinfo;
    FILE *fp;

    MALLOC_LOCK;
    __malloc_update_mallinfo();
    local_max_total_mem = max_total_mem;
    local_sbrked_mem = sbrked_mem;
    local_mallinfo = current_mallinfo;
    MALLOC_UNLOCK;
    fp = _stderr_r(reent_ptr);

    fiprintf(fp, "max system bytes = %10u\n", (unsigned int)local_max_total_mem);
    fiprintf(fp, "system bytes     = %10u\n", (unsigned int)local_sbrked_mem);
    fiprintf(fp, "in use bytes     = %10u\n", (unsigned int)(local_mallinfo.uordblks));
}
