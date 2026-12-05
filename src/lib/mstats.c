/* newlib libc/stdlib/mstats.c: malloc statistics entry points. */
#include <stdio.h>
#include <malloc.h>
#include <reent.h>

extern struct mallinfo _mallinfo_r(struct _reent *);
extern void _malloc_stats_r(struct _reent *);
extern int _mallopt_r(struct _reent *, int, int);

/* @implements 0x126d30 us mallinfo
   WHAT IT DOES: Returns the allocator statistics structure.
   HOW: _mallinfo_r (_REENT).
   WAITS: no
   entry: hidden result pointer; exit: struct mallinfo */
struct mallinfo mallinfo(void)
{
    return _mallinfo_r(_REENT);
}

/* @implements 0x126d60 us malloc_stats
   WHAT IT DOES: Prints the allocator statistics to stderr.
   HOW: _malloc_stats_r (_REENT).
   WAITS: no
   entry: none; exit: none */
void malloc_stats(void)
{
    _malloc_stats_r(_REENT);
}

/* @implements 0x126d84 us mallopt
   WHAT IT DOES: Sets an allocator parameter.
   HOW: _mallopt_r (_REENT, p, v).
   WAITS: no
   entry: p, v; exit: _mallopt_r result */
int mallopt(int p, int v)
{
    return _mallopt_r(_REENT, p, v);
}

/* @implements 0x126db0 us _mstats_r
   WHAT IT DOES: Prints a heading and then the allocator statistics.
   HOW: fiprintf (stderr, "Memory allocation statistics %s\n", s); _malloc_stats_r (ptr).
   WAITS: no
   entry: ptr, s; exit: none */
void _mstats_r(struct _reent *ptr, char *s)
{
    fiprintf(_stderr_r(ptr), "Memory allocation statistics %s\n", s);
    _malloc_stats_r(ptr);
}

/* @implements 0x126dec us mstats
   WHAT IT DOES: _mstats_r on the current reent block.
   HOW: _mstats_r (_REENT, s).
   WAITS: no
   entry: s; exit: none */
void mstats(char *s)
{
    _mstats_r(_REENT, s);
}
