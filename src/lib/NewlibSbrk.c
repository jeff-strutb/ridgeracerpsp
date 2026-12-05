/* The newlib _sbrk_r (retail 0x127a0c): the reentrant sbrk glue. */

struct _reent {
    int _errno;
};

extern int errno;
void *_sbrk(unsigned int incr);

/* @implements 0x127a0c us _sbrk_r
   WHAT IT DOES: C library sbrk: asks the system to move the heap end by incr bytes.
   HOW: clears errno, calls _sbrk, and copies errno into the reent when the call failed (-1).
   WAITS: no
   entry: ptr = reent, incr; exit: the old heap end or -1 */
void *_sbrk_r(struct _reent *ptr, unsigned int incr)
{
    char *ret;

    errno = 0;
    if ((ret = (char *)_sbrk(incr)) == (void *)-1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}
