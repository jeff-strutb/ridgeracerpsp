/* newlib libc/signal/signal.c: signal, raise and their reentrant forms. */
#include <_ansi.h>
#include <reent.h>
#include <signal.h>
#include <stdlib.h>
#include <errno.h>

extern int _kill_r(struct _reent *, int, int);
extern int _getpid_r(struct _reent *);
extern void *_malloc_r(struct _reent *, size_t);

/* @implements 0x127a68 us _init_signal_r
   WHAT IT DOES: Allocates the reent block's table of signal handlers, all SIG_DFL.
   HOW: _malloc_r of NSIG function pointers when the table is missing.
   WAITS: no
   entry: ptr; exit: 0, or -1 when malloc fails */
int _init_signal_r(struct _reent *ptr)
{
    int i;

    if (ptr->_sig_func == NULL) {
        ptr->_sig_func = (_sig_func_ptr *)_malloc_r(ptr, sizeof(_sig_func_ptr) * NSIG);
        if (ptr->_sig_func == NULL)
            return -1;

        for (i = 0; i < NSIG; i++)
            ptr->_sig_func[i] = SIG_DFL;
    }

    return 0;
}

/* @implements 0x127ac8 us _signal_r
   WHAT IT DOES: Installs a signal handler and returns the old one.
   HOW: validates sig (EINVAL, SIG_ERR), creates the handler table on first use, swaps the table entry.
   WAITS: no
   entry: ptr, sig, func; exit: previous handler or SIG_ERR */
_sig_func_ptr _signal_r(struct _reent *ptr, int sig, _sig_func_ptr func)
{
    _sig_func_ptr old_func;

    if (sig < 0 || sig >= NSIG) {
        ptr->_errno = EINVAL;
        return SIG_ERR;
    }

    if (ptr->_sig_func == NULL && _init_signal_r(ptr) != 0)
        return SIG_ERR;

    old_func = ptr->_sig_func[sig];
    ptr->_sig_func[sig] = func;

    return old_func;
}

/* @implements 0x127b50 us _raise_r
   WHAT IT DOES: Delivers a signal to the program.
   HOW: SIG_DFL kills the process (_kill_r on _getpid_r), SIG_IGN does nothing, SIG_ERR is an error, otherwise the handler is reset to SIG_DFL and called.
   WAITS: no
   entry: ptr, sig; exit: 0 on delivery, -1 for a bad signal, 1 for SIG_ERR */
int _raise_r(struct _reent *ptr, int sig)
{
    _sig_func_ptr func;

    if (sig < 0 || sig >= NSIG) {
        ptr->_errno = EINVAL;
        return -1;
    }

    if (ptr->_sig_func == NULL && _init_signal_r(ptr) != 0)
        return -1;

    func = ptr->_sig_func[sig];
    if (func == SIG_DFL)
        return _kill_r(ptr, _getpid_r(ptr), sig);
    else if (func == SIG_IGN)
        return 0;
    else if (func == SIG_ERR) {
        ptr->_errno = EINVAL;
        return 1;
    } else {
        ptr->_sig_func[sig] = SIG_DFL;
        func(sig);
        return 0;
    }
}

/* @implements 0x127c14 us __sigtramp_r
   WHAT IT DOES: Signal trampoline: runs the handler for sig, or reports what to do.
   HOW: 1 for SIG_DFL, 2 for SIG_ERR, 3 for SIG_IGN, otherwise resets the handler to SIG_DFL, calls it and returns 0.
   WAITS: no
   entry: ptr, sig; exit: as described, -1 for a bad signal */
int __sigtramp_r(struct _reent *ptr, int sig)
{
    _sig_func_ptr func;

    if (sig < 0 || sig >= NSIG) {
        return -1;
    }

    if (ptr->_sig_func == NULL && _init_signal_r(ptr) != 0)
        return -1;

    func = ptr->_sig_func[sig];
    if (func == SIG_DFL)
        return 1;
    else if (func == SIG_ERR)
        return 2;
    else if (func == SIG_IGN)
        return 3;
    else {
        ptr->_sig_func[sig] = SIG_DFL;
        func(sig);
        return 0;
    }
}

/* @implements 0x127cb0 us raise
   WHAT IT DOES: _raise_r on the current reent block.
   HOW: _raise_r (_REENT, sig).
   WAITS: no
   entry: sig; exit: as _raise_r */
int raise(int sig)
{
    return _raise_r(_REENT, sig);
}

/* @implements 0x127cd4 us signal
   WHAT IT DOES: _signal_r on the current reent block.
   HOW: _signal_r (_REENT, sig, func).
   WAITS: no
   entry: sig, func; exit: previous handler */
_sig_func_ptr signal(int sig, _sig_func_ptr func)
{
    return _signal_r(_REENT, sig, func);
}

/* @implements 0x127d00 us _init_signal
   WHAT IT DOES: _init_signal_r on the current reent block.
   HOW: _init_signal_r (_REENT).
   WAITS: no
   entry: none; exit: as _init_signal_r */
int _init_signal(void)
{
    return _init_signal_r(_REENT);
}

/* @implements 0x127d20 us __sigtramp
   WHAT IT DOES: __sigtramp_r on the current reent block.
   HOW: __sigtramp_r (_REENT, sig).
   WAITS: no
   entry: sig; exit: as __sigtramp_r */
int __sigtramp(int sig)
{
    return __sigtramp_r(_REENT, sig);
}
