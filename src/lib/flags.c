/* newlib libc/stdio/flags.c: __sflags. */
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <reent.h>

/* @implements 0x169cc8 us __sflags
   WHAT IT DOES: Converts an fopen mode string to stdio flags and open flags.
   HOW: the first letter (r, w, a) picks read, write (create, truncate) or append (create); a + or b+ after it turns it read/write (the mode string is read by offset, never advanced; append also sets __SAPP); an unknown first letter sets EINVAL and gives 0.
   WAITS: no
   entry: ptr, mode, optr; exit: the stdio flags (0 on error), *optr the open flags */
int __sflags(struct _reent *ptr, const char *mode, int *optr)
{
    register int ret, m, o;

    switch (*mode) {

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
        ret = __SWR | __SAPP;
        m = O_WRONLY;
        o = O_CREAT | O_APPEND;
        break;

    default: /* illegal mode */
        ptr->_errno = EINVAL;
        return 0;
    }

    /* [rwa]\+ or [rwa]b\+ means read and write */
    if (mode[1] && (mode[1] == '+' || mode[2] == '+')) {
        ret = __SRW;
        m = O_RDWR;
    }
    *optr = m | o;
    return ret;
}
