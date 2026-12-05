/* newlib libc/stdlib/mallocr.c (1.12): _memalign_r. */
#include "MallocrDefs.h"

/* @implements 0x125c78 us _memalign_r
   WHAT IT DOES: C memalign: returns a block whose address is a multiple of the alignment.
   HOW: asks _malloc_r for the size plus the alignment plus a minimum chunk, then frees the leading piece in front of the aligned address and the spare room behind the requested size.
   WAITS: no
   entry: reent_ptr, alignment, bytes; exit: the block, or 0 when the size overflows or the heap is exhausted */
void *_memalign_r(struct _reent *reent_ptr, size_t alignment, size_t bytes)
{
    INTERNAL_SIZE_T nb;
    char *m;
    mchunkptr p;
    char *brk;
    mchunkptr newp;
    INTERNAL_SIZE_T newsize;
    INTERNAL_SIZE_T leadsize;
    mchunkptr remainder;
    long remainder_size;

    if (alignment <= MALLOC_ALIGNMENT)
        return _malloc_r(reent_ptr, bytes);

    if (alignment < MINSIZE)
        alignment = MINSIZE;

    nb = request2size(bytes);
    if ((long)nb < 0 || nb < bytes)
        return 0;
    m = (char *)_malloc_r(reent_ptr, nb + alignment + MINSIZE);

    if (m == 0)
        return 0;

    MALLOC_LOCK;

    p = mem2chunk(m);

    if ((((unsigned long)(m)) % alignment) == 0) {
    } else {
        brk = (char *)mem2chunk(((unsigned long)(m + alignment - 1)) & -((signed)alignment));
        if ((long)(brk - (char *)(p)) < (long)MINSIZE)
            brk = brk + alignment;

        newp = (mchunkptr)brk;
        leadsize = brk - (char *)(p);
        newsize = chunksize(p) - leadsize;

        set_head(newp, newsize | PREV_INUSE);
        set_inuse_bit_at_offset(newp, newsize);
        set_head_size(p, leadsize);
        _free_r(reent_ptr, chunk2mem(p));
        p = newp;
    }

    remainder_size = chunksize(p) - nb;
    if (remainder_size >= (long)MINSIZE) {
        remainder = chunk_at_offset(p, nb);
        set_head(remainder, remainder_size | PREV_INUSE);
        set_head_size(p, nb);
        _free_r(reent_ptr, chunk2mem(remainder));
    }

    MALLOC_UNLOCK;
    return chunk2mem(p);
}
