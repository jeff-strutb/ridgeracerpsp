/* The newlib exit (retail 0x125b5c): runs the registered exit functions, then ends the program. */

struct _on_exit_args {
    void *_fnargs[32];
    unsigned int _fntypes;
};

struct _atexit {
    struct _atexit *_next;
    int _ind;
    void (*_fns[32])();
    struct _on_exit_args _on_exit_args;
};

struct _reent {
    int _errno;
    char pad1[56];
    void (*__cleanup)(struct _reent *);
    char pad2[264];
    struct _atexit *_atexit;
};

extern struct _reent *_impure_ptr;
void _exit(int code);

/* @draft 0x125b5c us exit
   WHAT IT DOES: C exit: calls every function registered with atexit/on_exit, newest first, then
   the stdio cleanup, then the system exit.
   HOW: walks the _atexit chain; a function whose bit is set in _fntypes also gets the exit code
   and its saved argument.
   WAITS: no
   entry: code = exit status; exit: does not return */
void exit(int code)
{
    register struct _atexit *p;
    register struct _on_exit_args *args;
    register int n;
    register int i;

    for (p = _impure_ptr->_atexit; p; p = p->_next) {
        args = &p->_on_exit_args;
        for (n = p->_ind, i = 1 << (n - 1); --n >= 0; i >>= 1)
            if (args->_fntypes & i)
                (*p->_fns[n])(code, args->_fnargs[n]);
            else
                (*p->_fns[n])();
    }
    if (_impure_ptr->__cleanup)
        (*_impure_ptr->__cleanup)(_impure_ptr);
    _exit(code);
}
