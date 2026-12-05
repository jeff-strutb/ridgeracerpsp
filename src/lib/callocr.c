/* newlib libc/stdlib/callocr.c (1.12): _calloc_r. */
#include "MallocrDefs.h"

/* @implements 0x130dc8 us _calloc_r
   WHAT IT DOES: Allocates n * size zeroed bytes.
   HOW: _malloc_r, then clears the whole chunk: up to 36 bytes with unrolled word stores (3, 5, 7 or 9 words), more through memset.
   WAITS: no
   entry: reent_ptr, n, elem_size; exit: the block, or null */
void *_calloc_r(struct _reent *reent_ptr, size_t n, size_t elem_size)
{
    INTERNAL_SIZE_T sz = n * elem_size;
    void *mem;
    mchunkptr p;
    INTERNAL_SIZE_T csz;

    mem = _malloc_r(reent_ptr, sz);
    if (mem == 0)
        return 0;

    p = mem2chunk(mem);
    csz = chunksize(p);

    MALLOC_ZERO(mem, csz - SIZE_SZ);
    return mem;
}
