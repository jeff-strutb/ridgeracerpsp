/* The newlib C library entry points in the unknown gap (retail 0x125c4c to 0x126f1c): the
   non-reentrant wrappers that pass the global reent (_impure_ptr) to the _r functions. */

struct _reent;

extern struct _reent *_impure_ptr;

void *_malloc_r(struct _reent *r, unsigned int n);
void *f_125c78(struct _reent *r, void *p, unsigned int n);
void _free_r(struct _reent *r, void *p);
int _puts_r(struct _reent *r, const char *s);

/* @implements 0x125b50 us __getreent
   WHAT IT DOES: Returns the current reent structure (the global one: there is a single thread of C library state).
   HOW: loads _impure_ptr.
   WAITS: no
   entry: see the signature; exit: see the signature */
struct _reent *__getreent(void)
{
    return _impure_ptr;
}

/* @implements 0x125c4c us realloc
   WHAT IT DOES: C realloc: resizes a heap block.
   HOW: f_125c78 with the global reent.
   WAITS: no
   entry: p = block or 0, n = new size; exit: the new block or 0 */
void *realloc(void *p, unsigned int n)
{
    return f_125c78(_impure_ptr, p, n);
}

/* @implements 0x125e14 us malloc
   WHAT IT DOES: C malloc: takes a block from the heap.
   HOW: _malloc_r with the global reent.
   WAITS: no
   entry: n = size; exit: the block or 0 */
void *malloc(unsigned int n)
{
    return _malloc_r(_impure_ptr, n);
}

/* @implements 0x125e38 us free
   WHAT IT DOES: C free: returns a heap block.
   HOW: _free_r with the global reent.
   WAITS: no
   entry: p = block; exit: none */
void free(void *p)
{
    _free_r(_impure_ptr, p);
}

/* @implements 0x126f1c us puts
   WHAT IT DOES: C puts: writes a string and a newline to stdout.
   HOW: _puts_r with the global reent.
   WAITS: no
   entry: s = string; exit: the _puts_r result */
int puts(const char *s)
{
    return _puts_r(_impure_ptr, s);
}
