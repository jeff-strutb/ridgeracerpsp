/* newlib libc/reent/signalr.c: _kill_r, _getpid_r. */
#include <_ansi.h>
#include <reent.h>
#include <unistd.h>
#undef errno
extern int errno;

extern int _kill(int, int);
extern int _getpid(void);

/* @implements 0x127d44 us _kill_r
   WHAT IT DOES: Reentrant kill stub: calls _kill and copies a failed errno into the reent block.
   HOW: clears errno, calls _kill (pid, sig); on -1 with errno set, stores it in ptr->_errno.
   WAITS: no
   entry: ptr, pid, sig; exit: _kill result */
int _kill_r(struct _reent *ptr, int pid, int sig)
{
    int ret;

    errno = 0;
    if ((ret = _kill(pid, sig)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

/* @implements 0x127da8 us _getpid_r
   WHAT IT DOES: Reentrant getpid stub.
   HOW: _getpid ().
   WAITS: no
   entry: ptr (unused); exit: the process id */
int _getpid_r(struct _reent *ptr)
{
    return _getpid();
}
