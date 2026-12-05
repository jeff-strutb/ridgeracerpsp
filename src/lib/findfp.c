/* newlib libc/stdio/findfp.c: stdio initialisation and FILE allocation. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <reent.h>

#define CHECK_INIT(ptr) \
    do { \
        if (!(ptr)->__sdidinit) \
            __sinit(ptr); \
    } while (0)

#define NDYNAMIC 4 /* add four more whenever necessary */

extern int __sread(void *, char *, int);
extern int __swrite(void *, const char *, int);
extern fpos_t __sseek(void *, fpos_t, int);
extern int __sclose(void *);
extern void *_malloc_r(struct _reent *, size_t);
extern int _fwalk(struct _reent *, int (*)(FILE *));
extern int fclose(FILE *);
extern void _cleanup_r(struct _reent *);
extern void __sinit(struct _reent *);

/* @implements 0x12d254 us std
   WHAT IT DOES: Initialises one of the three standard FILE blocks.
   HOW: clears the buffer fields, sets flags and descriptor and installs the library's read, write, seek and close functions with the FILE itself as cookie.
   WAITS: no
   entry: ptr, flags, file, data; exit: none */
static void std(FILE *ptr, int flags, int file, struct _reent *data)
{
    ptr->_p = 0;
    ptr->_r = 0;
    ptr->_w = 0;
    ptr->_flags = flags;
    ptr->_file = file;
    ptr->_bf._base = 0;
    ptr->_bf._size = 0;
    ptr->_lbfsize = 0;
    ptr->_cookie = ptr;
    ptr->_read = __sread;
    ptr->_write = __swrite;
    ptr->_seek = __sseek;
    ptr->_close = __sclose;
}

/* @implements 0x12d2ac us __sfmoreglue
   WHAT IT DOES: Allocates a block of n more FILE structures.
   HOW: one _malloc_r for the glue header and n FILEs, which are zeroed and chained.
   WAITS: no
   entry: d, n; exit: the glue block, or null */
struct _glue *__sfmoreglue(struct _reent *d, register int n)
{
    struct _glue *g;
    FILE *p;

    g = (struct _glue *)_malloc_r(d, sizeof(*g) + n * sizeof(FILE));
    if (g == NULL)
        return NULL;
    p = (FILE *)(g + 1);
    g->_next = NULL;
    g->_niobs = n;
    g->_iobs = p;
    memset(p, 0, n * sizeof(FILE));
    return g;
}

/* @implements 0x12d320 us __sfp
   WHAT IT DOES: Finds a free FILE structure, growing the pool when all are used.
   HOW: scans the glue chain for a block with _flags == 0, chaining NDYNAMIC more when none is free; ENOMEM and null when that fails; the found block is reset and reserved.
   WAITS: no
   entry: d; exit: the FILE, or null */
FILE *__sfp(struct _reent *d)
{
    FILE *fp;
    int n;
    struct _glue *g;

    CHECK_INIT(_REENT);
    for (g = &_REENT->__sglue;; g = g->_next) {
        for (fp = g->_iobs, n = g->_niobs; --n >= 0; fp++)
            if (fp->_flags == 0)
                goto found;
        if (g->_next == NULL && (g->_next = __sfmoreglue(d, NDYNAMIC)) == NULL)
            break;
    }
    d->_errno = ENOMEM;
    return NULL;

found:
    fp->_flags = 1; /* reserve this slot; caller sets real flags */
    fp->_file = -1; /* no file */
    fp->_p = NULL; /* no current pointer */
    fp->_w = 0; /* nothing to read or write */
    fp->_r = 0;
    fp->_bf._base = NULL; /* no buffer */
    fp->_bf._size = 0;
    fp->_lbfsize = 0; /* not line buffered */
    fp->_ub._base = NULL; /* no ungetc buffer */
    fp->_ub._size = 0;
    fp->_lb._base = NULL; /* no line buffer */
    fp->_lb._size = 0;
    return fp;
}

/* @implements 0x12d404 us _cleanup_r
   WHAT IT DOES: Flushes every stream (run at exit).
   HOW: _fwalk (ptr, fflush).
   WAITS: no
   entry: ptr; exit: none */
void _cleanup_r(struct _reent *ptr)
{
    _fwalk(ptr, fflush);
}

/* @implements 0x12d424 us _cleanup
   WHAT IT DOES: _cleanup_r on the current reent block.
   HOW: _cleanup_r (_REENT).
   WAITS: no
   entry: none; exit: none */
void _cleanup(void)
{
    _cleanup_r(_REENT);
}

/* @implements 0x12d448 us __sinit
   WHAT IT DOES: First time stdio setup: registers the exit cleanup, makes the glue block of the three standard streams and initialises stdin, stdout and stderr.
   HOW: newlib __sinit without the already-done test (callers test __sdidinit): stdin reads, stdout writes line buffered, stderr writes unbuffered.
   WAITS: no
   entry: s; exit: none */
void __sinit(struct _reent *s)
{
    /* make sure we clean up on exit */
    s->__cleanup = _cleanup_r; /* conservative */

    s->__sdidinit = 1;

    s->__sglue._next = NULL;
    s->__sglue._niobs = 3;
    s->__sglue._iobs = &s->__sf[0];

    std(s->_stdin, __SRD, 0, s);
    std(s->_stdout, __SWR | __SLBF, 1, s);
    std(s->_stderr, __SWR | __SNBF, 2, s);
}
