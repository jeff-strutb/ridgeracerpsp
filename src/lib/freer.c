/* newlib libc/stdlib/mallocr.c (1.12): _free_r and _malloc_trim_r. */
#include "MallocrDefs.h"

/* @implements 0x12d500 us _free_r
   WHAT IT DOES: C free: returns a block to the heap.
   HOW: merges the chunk with a free neighbour before or after it, or with the top chunk (and trims the heap when top is large), else links it into its size bin.
   WAITS: no
   entry: reent_ptr, mem; exit: none */
void _free_r(struct _reent *reent_ptr, void *mem)
{
    mchunkptr p;
    INTERNAL_SIZE_T hd;
    INTERNAL_SIZE_T sz;
    int idx;
    mchunkptr next;
    INTERNAL_SIZE_T nextsz;
    INTERNAL_SIZE_T prevsz;
    mchunkptr bck;
    mchunkptr fwd;
    int islr;

    if (mem == 0)
        return;

    MALLOC_LOCK;

    p = mem2chunk(mem);
    hd = p->size;

    sz = hd & ~PREV_INUSE;
    next = chunk_at_offset(p, sz);
    nextsz = chunksize(next);

    if (next == top) {
        sz += nextsz;

        if (!(hd & PREV_INUSE)) {
            prevsz = p->prev_size;
            p = chunk_at_offset(p, -prevsz);
            sz += prevsz;
            unlink(p, bck, fwd);
        }

        set_head(p, sz | PREV_INUSE);
        top = p;
        if ((unsigned long)(sz) >= (unsigned long)trim_threshold)
            _malloc_trim_r(reent_ptr, top_pad);
        MALLOC_UNLOCK;
        return;
    }

    set_head(next, nextsz);

    islr = 0;

    if (!(hd & PREV_INUSE)) {
        prevsz = p->prev_size;
        p = chunk_at_offset(p, -prevsz);
        sz += prevsz;

        if (p->fd == last_remainder)
            islr = 1;
        else
            unlink(p, bck, fwd);
    }

    if (!(inuse_bit_at_offset(next, nextsz))) {
        sz += nextsz;

        if (!islr && next->fd == last_remainder) {
            islr = 1;
            link_last_remainder(p);
        } else
            unlink(next, bck, fwd);
    }

    set_head(p, sz | PREV_INUSE);
    set_foot(p, sz);
    if (!islr)
        frontlink(p, sz, idx, bck, fwd);

    MALLOC_UNLOCK;
}

/* @implements 0x12d790 us _malloc_trim_r
   WHAT IT DOES: Gives the unused top of the heap back to the system, keeping pad bytes.
   HOW: rounds the surplus of the top chunk down to whole pages, checks sbrk(0) still ends at top, and sbrks the surplus away.
   WAITS: no
   entry: reent_ptr, pad; exit: 1 if memory was released, else 0 */
int _malloc_trim_r(struct _reent *reent_ptr, size_t pad)
{
    long top_size;
    long extra;
    char *current_brk;
    char *new_brk;

    unsigned long pagesz = malloc_getpagesize;

    MALLOC_LOCK;

    top_size = chunksize(top);
    extra = ((top_size - pad - MINSIZE + (pagesz - 1)) / pagesz - 1) * pagesz;

    if (extra < (long)pagesz) {
        MALLOC_UNLOCK;
        return 0;
    } else {
        current_brk = (char *)(MORECORE(0));
        if (current_brk != (char *)(top) + top_size) {
            MALLOC_UNLOCK;
            return 0;
        } else {
            new_brk = (char *)(MORECORE(-extra));

            if (new_brk == (char *)(MORECORE_FAILURE)) {
                current_brk = (char *)(MORECORE(0));
                top_size = current_brk - (char *)top;
                if (top_size >= (long)MINSIZE) {
                    sbrked_mem = current_brk - sbrk_base;
                    set_head(top, top_size | PREV_INUSE);
                }
                MALLOC_UNLOCK;
                return 0;
            } else {
                set_head(top, (top_size - extra) | PREV_INUSE);
                sbrked_mem -= extra;
                MALLOC_UNLOCK;
                return 1;
            }
        }
    }
}
