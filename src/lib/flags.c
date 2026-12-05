/* newlib libc/stdio/flags.c: __sflags. */
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <reent.h>

/* @draft 0x169cc8 us __sflags
   NOTE: 4 bytes over. Retail tests *mode == 0 first (skip), then *mode == '+', then mode[1] == '+' with no 'b' compare; the forms tried (*mode == '+' || (*mode == 'b' && mode[1] == '+'), the b skipped first, *mode && mode[1] == '+') all give 168 bytes; cause not found.
   WHAT IT DOES: Converts an fopen mode string to stdio flags and open flags.
   HOW: the first letter (r, w, a) picks read, write (create, truncate) or append (create); a following + (or b+) turns it read/write; an unknown first letter sets EINVAL and gives 0.
   WAITS: no
   entry: ptr, mode, optr; exit: the stdio flags (0 on error), *optr the open flags */
int __sflags(struct _reent *ptr, const char *mode, int *optr)
{
    register int ret, m, o;

    switch (*mode++) {

    case 'r': /* open for reading */
        ret = __SRD;
        m = O_RDONLY;
        o = 0;
        break;

    case 'w': /* open for writing */
        ret = __SWR;
        m = O_WRONLY;
        o = O_CREAT | O_TRUNC;
        break;

    case 'a': /* open for appending */
        ret = __SWR;
        m = O_WRONLY;
        o = O_CREAT | O_APPEND;
        break;

    default: /* illegal mode */
        ptr->_errno = EINVAL;
        return 0;
    }

    /* [rwa]\+ or [rwa]b\+ means read and write */
    if (*mode == '+' || (*mode && mode[1] == '+')) {
        ret = __SRW;
        m = O_RDWR;
    }
    *optr = m | o;
    return ret;
}
