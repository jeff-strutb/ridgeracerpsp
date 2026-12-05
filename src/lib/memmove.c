/* newlib 1.12 libc/string/memmove.c: memmove. */
#include <string.h>

/* Nonzero if either X or Y is not aligned on a "long" boundary.  */
#define UNALIGNED(X, Y) (((long)X & (sizeof(long) - 1)) | ((long)Y & (sizeof(long) - 1)))

/* How many bytes are copied each iteration of the 4X unrolled loop.  */
#define BIGBLOCKSIZE (sizeof(long) << 2)

/* How many bytes are copied each iteration of the word copy loop.  */
#define LITTLEBLOCKSIZE (sizeof(long))

/* Threshhold for punting to the byte copier.  */
#define TOO_SMALL(LEN) ((LEN) < BIGBLOCKSIZE)

/* @draft 0x126800 us memmove
   NOTE: not newlib's generic memmove. The PSP libc member (debug info: functions do_copy, do_rcopy, copy_with_byte; variables dst src wdst wsrc len lc ofs tmp res tmp0..tmp3) has forward and backward word copy with unaligned handling. 992 bytes retail; this generic source is 296. Needs a rewrite from the retail listing.
   WHAT IT DOES: Copies length bytes from src to dst, correct for overlapping blocks; returns dst.
   HOW: newlib memmove: a destructive overlap (src below dst, ranges crossing) is copied backwards bytewise; otherwise as memcpy: four longs per step when both pointers are long aligned and the block is at least 16 bytes, then longs, then bytes.
   WAITS: no
   entry: dst_void, src_void, length; exit: dst_void */
void *memmove(void *dst_void, const void *src_void, size_t length)
{
    char *dst = dst_void;
    const char *src = src_void;
    long *aligned_dst;
    const long *aligned_src;

    if (src < dst && dst < src + length) {
        /* Destructive overlap...have to copy backwards */
        src += length;
        dst += length;
        while (length--) {
            *--dst = *--src;
        }
    } else {
        /* Use optimizing algorithm for a non-destructive copy to closely
           match memcpy. If the size is small or either SRC or DST is unaligned,
           then punt into the byte copy loop.  This should be rare.  */
        if (!TOO_SMALL(length) && !UNALIGNED(src, dst)) {
            aligned_dst = (long *)dst;
            aligned_src = (long *)src;

            /* Copy 4X long words at a time if possible.  */
            while (length >= BIGBLOCKSIZE) {
                *aligned_dst++ = *aligned_src++;
                *aligned_dst++ = *aligned_src++;
                *aligned_dst++ = *aligned_src++;
                *aligned_dst++ = *aligned_src++;
                length -= BIGBLOCKSIZE;
            }

            /* Copy one long word at a time if possible.  */
            while (length >= LITTLEBLOCKSIZE) {
                *aligned_dst++ = *aligned_src++;
                length -= LITTLEBLOCKSIZE;
            }

            /* Pick up any residual with a byte copier.  */
            dst = (char *)aligned_dst;
            src = (char *)aligned_src;
        }

        while (length--) {
            *dst++ = *src++;
        }
    }

    return dst_void;
}
