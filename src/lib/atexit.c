/* newlib libc/stdlib/atexit.c: atexit. */
#include <stdlib.h>
#include <reent.h>

/* @implements 0x1258ac us atexit
   WHAT IT DOES: Registers a function to run at exit.
   HOW: newlib atexit: appends fn to the current atexit block of the reent; a full block (32 entries) is chained with a freshly malloc'd one; -1 when that fails.
   WAITS: no
   entry: fn; exit: 0, or -1 when out of memory */
int atexit(void (*fn)(void))
{
    register struct _atexit *p;

    if ((p = _REENT->_atexit) == NULL)
        _REENT->_atexit = p = &_REENT->_atexit0;
    if (p->_ind >= _ATEXIT_SIZE) {
        if ((p = (struct _atexit *)malloc(sizeof(struct _atexit))) == NULL)
            return -1;
        p->_ind = 0;
        p->_on_exit_args._fntypes = 0;
        p->_next = _REENT->_atexit;
        _REENT->_atexit = p;
    }
    p->_fns[p->_ind++] = fn;
    return 0;
}
