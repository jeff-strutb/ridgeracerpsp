/* newlib libc/reent/reent.c: reclaiming a reent block and running atexit functions. */
#include <_ansi.h>
#include <reent.h>
#include <stdlib.h>
#include <stdio.h>

extern void _free_r(struct _reent *, void *);

/* @implements 0x12f874 us cleanup_glue
   WHAT IT DOES: Frees a chain of FILE blocks, last block first.
   HOW: recurses to the end of the chain, then _free_r on each block on the way back.
   WAITS: no
   entry: ptr, glue; exit: none */
static void cleanup_glue(struct _reent *ptr, struct _glue *glue)
{
    /* Have to reclaim these in reverse order: */
    if (glue->_next)
        cleanup_glue(ptr, glue->_next);

    _free_r(ptr, glue);
}

/* @draft 0x12f8c8 us _reclaim_reent
   NOTE: retail is 8 bytes longer: two moves (s0 = a1; a1 = s0) in the atexit block free loop that the compiler drops here; cause not found.
   WHAT IT DOES: Frees everything a (non current) reent block allocated.
   HOW: the Bigint free lists of the number converter and their table, the extra atexit blocks, the conversion buffer, and (when stdio was set up) the stdio cleanup call and the chain of extra FILE blocks.
   WAITS: no
   entry: ptr; exit: none */
void _reclaim_reent(struct _reent *ptr)
{
    struct _atexit *p, *q;
    if (ptr != _impure_ptr) {
        /* used by mprec routines. */
        if (ptr->_freelist) {
            int i;
            for (i = 0; i < 15 /* _Kmax */; i++) {
                struct _Bigint *thisone, *nextone;

                nextone = ptr->_freelist[i];
                while (nextone) {
                    thisone = nextone;
                    nextone = nextone->_next;
                    _free_r(ptr, thisone);
                }
            }

            _free_r(ptr, ptr->_freelist);
        }

        /* atexit stuff */
        if ((ptr->_atexit) && (ptr->_atexit != &ptr->_atexit0)) {
            p = ptr->_atexit;
            while (p != &ptr->_atexit0) {
                q = p->_next;
                _free_r(ptr, p);
                p = q;
            }
        }

        if (ptr->_cvtbuf)
            _free_r(ptr, ptr->_cvtbuf);

        if (ptr->__sdidinit) {
            /* cleanup won't reclaim memory 'coz usually it's run
               before the program exits, and so can't be sure */
            (*ptr->__cleanup)(ptr);

            if (ptr->__sglue._next)
                cleanup_glue(ptr, ptr->__sglue._next);
        }
    }
}

/* @implements 0x12f9e4 us _wrapup_reent
   WHAT IT DOES: Runs the registered atexit functions and the stdio cleanup of a reent block.
   HOW: walks the chain of atexit blocks, calling each block's functions from the last registered down, then calls __cleanup.
   WAITS: no
   entry: ptr (null means the current block); exit: none */
void _wrapup_reent(struct _reent *ptr)
{
    register struct _atexit *p;
    register int n;

    if (ptr == NULL)
        ptr = _REENT;

    for (p = ptr->_atexit; p; p = p->_next)
        for (n = p->_ind; --n >= 0;)
            (*p->_fns[n])();
    if (ptr->__cleanup)
        (*ptr->__cleanup)(ptr);
}
