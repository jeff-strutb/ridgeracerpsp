/* newlib libc/stdlib/getenv.c: _findenv, getenv. */
#include <stdlib.h>
#include <string.h>
#include <reent.h>

extern char *_findenv_r(struct _reent *, const char *, int *);

/* @implements 0x16a658 us _findenv
   WHAT IT DOES: Finds an environment entry and its index.
   HOW: _findenv_r on the current reent block.
   WAITS: no
   entry: name, offset; exit: the value, or null */
char *_findenv(register const char *name, int *offset)
{
    return _findenv_r(_REENT, name, offset);
}

/* @implements 0x16a684 us getenv
   WHAT IT DOES: Value of an environment variable.
   HOW: _findenv_r on the current reent block, discarding the index.
   WAITS: no
   entry: name; exit: the value, or null */
char *getenv(const char *name)
{
    int offset;

    return _findenv_r(_REENT, name, &offset);
}
