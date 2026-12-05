/* newlib libc/stdlib/getenv_r.c: _findenv_r, _getenv_r. */
#include <stdlib.h>
#include <string.h>
#include <reent.h>

extern char **environ;
extern void __env_lock(struct _reent *);
extern void __env_unlock(struct _reent *);
#define ENV_LOCK __env_lock(reent_ptr)
#define ENV_UNLOCK __env_unlock(reent_ptr)

/* @draft 0x16a6ac us _findenv_r
   NOTE: 8 bytes over in retail: retail reloads the environ pointer (and its first entry) for the search loop after the length loop where this source keeps the value of the first test; cause not found.
   WHAT IT DOES: Searches the environment for NAME= and returns the text after the '='.
   HOW: under the environment lock, compares each entry's first len characters (len = the name up to a '=') with strncmp and checks that an '=' follows; *offset gets the entry's index.
   WAITS: no
   entry: reent_ptr, name, offset; exit: the value, or null */
char *_findenv_r(struct _reent *reent_ptr, register const char *name, int *offset)
{
    register int len;
    register char **p;
    const char *c;

    ENV_LOCK;
    if (!*environ) {
        ENV_UNLOCK;
        return NULL;
    }

    c = name;
    len = 0;
    while (*c && *c != '=') {
        c++;
        len++;
    }

    for (p = environ; *p; ++p)
        if (!strncmp(*p, name, len))
            if (*(c = *p + len) == '=') {
                *offset = p - environ;
                ENV_UNLOCK;
                return (char *)++c;
            }
    ENV_UNLOCK;
    return NULL;
}

/* @implements 0x16a7dc us _getenv_r
   WHAT IT DOES: Value of an environment variable, for a given reent block.
   HOW: _findenv_r, discarding the index.
   WAITS: no
   entry: reent_ptr, name; exit: the value, or null */
char *_getenv_r(struct _reent *reent_ptr, const char *name)
{
    int offset;

    return _findenv_r(reent_ptr, name, &offset);
}
