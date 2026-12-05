/* newlib libc/stdio/fileno.c: fileno. */
#include <stdio.h>
#include <reent.h>

extern void __sinit(struct _reent *);

#define CHECK_INIT(ptr) \
    do { \
        if (!(ptr)->__sdidinit) \
            __sinit(ptr); \
    } while (0)

/* @implements 0x169c80 us fileno
   WHAT IT DOES: The descriptor of a stream.
   HOW: sets up stdio if needed, returns fp->_file.
   WAITS: no
   entry: f; exit: the descriptor */
int fileno(FILE *f)
{
    CHECK_INIT(_REENT);
    return f->_file;
}
