/* newlib libc/stdio/fwalk.c: _fwalk. */
#include <stdio.h>
#include <reent.h>

/* @implements 0x12dcc0 us _fwalk
   WHAT IT DOES: Calls a function on every open stream and ORs the results.
   HOW: walks the chain of FILE blocks of the given reent block (__sglue) unless it is the current one, then the chain of the current reent block; a stream is open when its _flags are nonzero.
   WAITS: no
   entry: ptr, function; exit: the OR of the results */
int _fwalk(struct _reent *ptr, register int (*function)(FILE *))
{
    register FILE *fp;
    register int n, ret;
    register struct _glue *g;

    ret = 0;
    if (ptr != _REENT) {
        for (g = &ptr->__sglue; g != NULL; g = g->_next)
            for (fp = g->_iobs, n = g->_niobs; --n >= 0; fp++)
                if (fp->_flags != 0)
                    ret |= (*function)(fp);
    }
    for (g = &_REENT->__sglue; g != NULL; g = g->_next)
        for (fp = g->_iobs, n = g->_niobs; --n >= 0; fp++)
            if (fp->_flags != 0)
                ret |= (*function)(fp);
    return ret;
}
