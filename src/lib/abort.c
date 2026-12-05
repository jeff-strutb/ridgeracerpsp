/* newlib libc/stdlib/abort.c: abort. */
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

/* @implements 0x125894 us abort
   WHAT IT DOES: Terminates the program abnormally.
   HOW: raises SIGABRT; if that returns, exits with status 1.
   WAITS: no
   entry: none; exit: does not return */
void abort(void)
{
    raise(SIGABRT);
    _exit(1);
}
