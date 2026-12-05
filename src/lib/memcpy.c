/* newlib 1.12 libc/string/memcpy.c: memcpy. */
#include <string.h>

/* Nonzero if either X or Y is not aligned on a "long" boundary.  */
#define UNALIGNED(X, Y) (((long)X & (sizeof(long) - 1)) | ((long)Y & (sizeof(long) - 1)))

/* How many bytes are copied each iteration of the 4X unrolled loop.  */
#define BIGBLOCKSIZE (sizeof(long) << 2)

/* How many bytes are copied each iteration of the word copy loop.  */
#define LITTLEBLOCKSIZE (sizeof(long))

/* Threshhold for punting to the byte copier.  */
#define TOO_SMALL(LEN) ((LEN) < BIGBLOCKSIZE)

/* @draft 0x12668c us memcpy
   NOTE: not newlib's generic memcpy. The PSP libc member (libc.a memcpy.o, debug info: source memcpy.c lines 59-170, variables dst0 src0 len0 dst src aligned_dst aligned_src len iter tmp0..tmp3 tmp int_src int_dst) copies 16 bytes per step when both pointers are word aligned and assembles words from bytes (lbu/sll/or, ror) when they are not. 324 bytes retail; this generic source is 204. Needs a rewrite from the retail listing.
   WHAT IT DOES: Copies n bytes from src to dst (blocks must not overlap); returns dst.
   HOW: newlib memcpy: when both pointers are long aligned and n is at least 16, copies four longs per step, then single longs, then the tail bytewise; otherwise bytewise.
   WAITS: no
   entry: dst0, src0, len0; exit: dst0 */
void *memcpy(void *dst0, const void *src0, size_t len0)
{
    char *dst = dst0;
    const char *src = src0;
    long *aligned_dst;
    const long *aligned_src;
    unsigned int len = len0;

    /* If the size is small, or either SRC or DST is unaligned,
       then punt into the byte copy loop.  This should be rare.  */
    if (!TOO_SMALL(len) && !UNALIGNED(src, dst)) {
        aligned_dst = (long *)dst;
        aligned_src = (long *)src;

        /* Copy 4X long words at a time if possible.  */
        while (len >= BIGBLOCKSIZE) {
            *aligned_dst++ = *aligned_src++;
            *aligned_dst++ = *aligned_src++;
            *aligned_dst++ = *aligned_src++;
            *aligned_dst++ = *aligned_src++;
            len -= BIGBLOCKSIZE;
        }

        /* Copy one long word at a time if possible.  */
        while (len >= LITTLEBLOCKSIZE) {
            *aligned_dst++ = *aligned_src++;
            len -= LITTLEBLOCKSIZE;
        }

        /* Pick up any residual with a byte copier.  */
        dst = (char *)aligned_dst;
        src = (char *)aligned_src;
    }

    while (len--)
        *dst++ = *src++;

    return dst0;
}
