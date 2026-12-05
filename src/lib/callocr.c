/* newlib libc/stdlib/callocr.c: _calloc_r. */
#include <stdlib.h>
#include <string.h>
#include <reent.h>

extern void *_malloc_r(struct _reent *, size_t);
extern void *memset(void *, int, size_t);

/* The malloc chunk header of mallocr.c. */
typedef size_t INTERNAL_SIZE_T;
#define SIZE_SZ (sizeof(INTERNAL_SIZE_T))
#define SIZE_BITS 3
struct malloc_chunk {
    INTERNAL_SIZE_T prev_size;
    INTERNAL_SIZE_T size;
    struct malloc_chunk *fd;
    struct malloc_chunk *bk;
};
typedef struct malloc_chunk *mchunkptr;
#define mem2chunk(mem) ((mchunkptr)((char *)(mem)-2 * SIZE_SZ))
#define chunksize(p) ((p)->size & ~(SIZE_BITS))

/* @draft 0x130dc8 us _calloc_r
   NOTE: 23/48 words differ. Retail tests the clear size in bytes (sltiu 20, 28, 36, 37 on csz - 4) with the word count folded away; every source form tried keeps a shared srl 2 for the word count and so orders the compares differently; cause not found.
   WHAT IT DOES: Allocates n * size zeroed bytes.
   HOW: _malloc_r, then clears the whole chunk: up to 36 bytes with unrolled word stores (3, 5, 7 or 9 words), more through memset.
   WAITS: no
   entry: ptr, n, size; exit: the block, or null */
void *_calloc_r(struct _reent *ptr, size_t n, size_t size)
{
    void *mem;
    mchunkptr p;
    INTERNAL_SIZE_T csz;
    INTERNAL_SIZE_T *d;
    INTERNAL_SIZE_T clearsize;

    n *= size;
    mem = _malloc_r(ptr, n);
    if (mem == 0)
        return 0;

    p = mem2chunk(mem);
    csz = chunksize(p);

    /* Unroll clear of <= 36 bytes (72 if 8byte sizes) */
    d = (INTERNAL_SIZE_T *)mem;
    clearsize = csz - SIZE_SZ;
    if ((clearsize / sizeof(INTERNAL_SIZE_T)) > 9)
        memset(d, 0, clearsize);
    else {
        if ((clearsize / sizeof(INTERNAL_SIZE_T)) > 4) {
            *d++ = 0;
            *d++ = 0;
            if ((clearsize / sizeof(INTERNAL_SIZE_T)) > 6) {
                *d++ = 0;
                *d++ = 0;
                if ((clearsize / sizeof(INTERNAL_SIZE_T)) > 8) {
                    *d++ = 0;
                    *d++ = 0;
                }
            }
        }
        *(d + 0) = 0;
        *(d + 1) = 0;
        *(d + 2) = 0;
    }

    return mem;
}
