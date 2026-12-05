/* newlib libc/stdlib/mallocr.c (1.12): _realloc_r. */
#include "MallocrDefs.h"

/* @implements 0x12f304 us _realloc_r
   WHAT IT DOES: C realloc: resizes a block, keeping its contents.
   HOW: grows in place into the following free chunk or into top, else backwards into a free previous chunk (copying down), else mallocs a new block, copies and frees the old one; a surplus at the end is split off and freed.
   WAITS: no
   entry: reent_ptr, oldmem, bytes; exit: the block, or 0 */
void *_realloc_r(struct _reent *reent_ptr, void *oldmem, size_t bytes)
{
    INTERNAL_SIZE_T nb;

    mchunkptr oldp;
    INTERNAL_SIZE_T oldsize;

    mchunkptr newp;
    INTERNAL_SIZE_T newsize;
    void *newmem;

    mchunkptr next;
    INTERNAL_SIZE_T nextsize;

    mchunkptr prev;
    INTERNAL_SIZE_T prevsize;

    mchunkptr remainder;
    INTERNAL_SIZE_T remainder_size;

    mchunkptr bck;
    mchunkptr fwd;

    if (oldmem == 0)
        return _malloc_r(reent_ptr, bytes);

    MALLOC_LOCK;

    newp = oldp = mem2chunk(oldmem);
    newsize = oldsize = chunksize(oldp);

    nb = request2size(bytes);
    if ((long)nb < 0 || nb < bytes)
        return 0;

    if ((long)(oldsize) < (long)(nb)) {
        next = chunk_at_offset(oldp, oldsize);
        if (next == top || !inuse(next)) {
            nextsize = chunksize(next);

            if (next == top) {
                if ((long)(nextsize + newsize) >= (long)(nb + MINSIZE)) {
                    newsize += nextsize;
                    top = chunk_at_offset(oldp, nb);
                    set_head(top, (newsize - nb) | PREV_INUSE);
                    set_head_size(oldp, nb);
                    MALLOC_UNLOCK;
                    return chunk2mem(oldp);
                }
            } else if (((long)(nextsize + newsize) >= (long)(nb))) {
                unlink(next, bck, fwd);
                newsize += nextsize;
                goto split;
            }
        } else {
            next = 0;
            nextsize = 0;
        }

        if (!prev_inuse(oldp)) {
            prev = prev_chunk(oldp);
            prevsize = chunksize(prev);

            if (next != 0) {
                if (next == top) {
                    if ((long)(nextsize + prevsize + newsize) >= (long)(nb + MINSIZE)) {
                        unlink(prev, bck, fwd);
                        newp = prev;
                        newsize += prevsize + nextsize;
                        newmem = chunk2mem(newp);
                        MALLOC_COPY(newmem, oldmem, oldsize - SIZE_SZ);
                        top = chunk_at_offset(newp, nb);
                        set_head(top, (newsize - nb) | PREV_INUSE);
                        set_head_size(newp, nb);
                        MALLOC_UNLOCK;
                        return newmem;
                    }
                } else if (((long)(nextsize + prevsize + newsize) >= (long)(nb))) {
                    unlink(next, bck, fwd);
                    unlink(prev, bck, fwd);
                    newp = prev;
                    newsize += nextsize + prevsize;
                    newmem = chunk2mem(newp);
                    MALLOC_COPY(newmem, oldmem, oldsize - SIZE_SZ);
                    goto split;
                }
            }

            if (prev != 0 && (long)(prevsize + newsize) >= (long)nb) {
                unlink(prev, bck, fwd);
                newp = prev;
                newsize += prevsize;
                newmem = chunk2mem(newp);
                MALLOC_COPY(newmem, oldmem, oldsize - SIZE_SZ);
                goto split;
            }
        }

        newmem = _malloc_r(reent_ptr, bytes);

        if (newmem == 0) {
            MALLOC_UNLOCK;
            return 0;
        }

        if ((newp = mem2chunk(newmem)) == next_chunk(oldp)) {
            newsize += chunksize(newp);
            newp = oldp;
            goto split;
        }

        MALLOC_COPY(newmem, oldmem, oldsize - SIZE_SZ);
        _free_r(reent_ptr, oldmem);
        MALLOC_UNLOCK;
        return newmem;
    }

split:
    if (newsize - nb >= MINSIZE) {
        remainder = chunk_at_offset(newp, nb);
        remainder_size = newsize - nb;
        set_head_size(newp, nb);
        set_head(remainder, remainder_size | PREV_INUSE);
        set_inuse_bit_at_offset(remainder, remainder_size);
        _free_r(reent_ptr, chunk2mem(remainder));
    } else {
        set_head_size(newp, newsize);
        set_inuse_bit_at_offset(newp, newsize);
    }

    MALLOC_UNLOCK;
    return chunk2mem(newp);
}
