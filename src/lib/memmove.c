/* PSP libc memmove: do_copy (forward) and do_rcopy (backward), word copies with a byte assembling path for mismatched alignment. */
/* @cflags: -falign-loops=64 */
/* Why: retail memmove.o has .text aligned 64 with nop padding before its word and byte loops; memcpy.o has none. */
#include <string.h>

/* The unaligned path builds a word from four byte loads and stores it as four byte stores. */
#define LOAD_WORD_FROM_BYTES(tmp, p) \
    __asm__ volatile(".set push\n\t.set noat\n\t" \
                     "lbu %0, 3(%1)\n\tsll %0, %0, 8\n\t" \
                     "lbu $1, 2(%1)\n\tor %0, %0, $1\n\tsll %0, %0, 8\n\t" \
                     "lbu $1, 1(%1)\n\tor %0, %0, $1\n\tsll %0, %0, 8\n\t" \
                     "lbu $1, 0(%1)\n\tor %0, %0, $1\n\t.set pop" \
                     : "=&r"(tmp) \
                     : "r"(p))
#define STORE_WORD_AS_BYTES(tmp, p) \
    __asm__ volatile("sb %0, 0(%1)\n\trotr %0, %0, 8\n\t" \
                     "sb %0, 1(%1)\n\trotr %0, %0, 8\n\t" \
                     "sb %0, 2(%1)\n\trotr %0, %0, 8\n\t" \
                     "sb %0, 3(%1)\n\trotr %0, %0, 8" \
                     : "+r"(tmp) \
                     : "r"(p))

static inline __attribute__((always_inline)) char *do_rcopy(char *dst0, const char *src0, size_t len0)
{
    char *dst;
    const char *src;
    const long *wsrc;
    long *wdst;
    int len;
    int lc;

    dst0 += len0;
    src0 += len0;
    dst = dst0;
    src = src0;
    len = len0;
    if (len0 < 8)
        goto copy_with_byte;
    if (!(((unsigned long)src ^ (unsigned long)dst) & 3)) {
        int ofs = (unsigned long)src & 3;
        if (ofs) {
            switch (ofs) {
            case 3:
                *--dst = *--src;
            case 2:
                *--dst = *--src;
            case 1:
                *--dst = *--src;
            }
            len -= ofs;
        }
        lc = (unsigned int)len >> 4;
        len &= 15;
        wdst = (long *)dst;
        wsrc = (const long *)src;
        if (lc) {
            do {
                long tmp0, tmp1, tmp2, tmp3;
                wsrc -= 4;
                wdst -= 4;
                tmp0 = wsrc[0];
                tmp1 = wsrc[1];
                tmp2 = wsrc[2];
                tmp3 = wsrc[3];
                wdst[0] = tmp0;
                wdst[1] = tmp1;
                wdst[2] = tmp2;
                wdst[3] = tmp3;
            } while (--lc);
        }
        lc = (unsigned int)len >> 2;
        len &= 3;
        if (lc) {
            do {
                *--wdst = *--wsrc;
            } while (--lc);
        }
    } else {
        unsigned int tmp;
        wsrc = (const long *)src;
        lc = len / 4;
        len -= lc * 4;
        wdst = (long *)dst;
        while (lc) {
            wsrc--;
            LOAD_WORD_FROM_BYTES(tmp, wsrc);
            wdst--;
            lc--;
            STORE_WORD_AS_BYTES(tmp, wdst);
        }
    }
    dst = (char *)wdst;
    src = (const char *)wsrc;
copy_with_byte:
    while (len > 0) {
        *--dst = *--src;
        len--;
    }
    return dst0;
}

static inline __attribute__((always_inline)) char *do_copy(char *dst0, const char *src0, size_t len0)
{
    char *dst = dst0;
    const char *src = src0;
    const long *wsrc;
    long *wdst;
    int len = len0;
    int lc;

    if (len0 < 8)
        goto copy_with_byte;
    if (!(((unsigned long)src ^ (unsigned long)dst) & 3)) {
        int ofs = (unsigned long)src & 3;
        if (ofs) {
            ofs = 4 - ofs;
            switch (ofs) {
            case 3:
                *dst++ = *src++;
            case 2:
                *dst++ = *src++;
            case 1:
                *dst++ = *src++;
            }
            len -= ofs;
        }
        lc = (unsigned int)len >> 4;
        len &= 15;
        wdst = (long *)dst;
        wsrc = (const long *)src;
        if (lc) {
            do {
                long tmp0, tmp1, tmp2, tmp3;
                tmp0 = wsrc[0];
                tmp1 = wsrc[1];
                tmp2 = wsrc[2];
                tmp3 = wsrc[3];
                wdst[0] = tmp0;
                wdst[1] = tmp1;
                wdst[2] = tmp2;
                wdst[3] = tmp3;
                wsrc += 4;
                wdst += 4;
            } while (--lc);
        }
        lc = (unsigned int)len >> 2;
        len &= 3;
        if (lc) {
            do {
                *wdst++ = *wsrc++;
            } while (--lc);
        }
    } else {
        unsigned int tmp;
        wsrc = (const long *)src;
        lc = len / 4;
        len -= lc * 4;
        wdst = (long *)dst;
        while (lc) {
            LOAD_WORD_FROM_BYTES(tmp, wsrc);
            lc--;
            wsrc++;
            STORE_WORD_AS_BYTES(tmp, wdst);
            wdst++;
        }
    }
    dst = (char *)wdst;
    src = (const char *)wsrc;
copy_with_byte:
    while (len > 0) {
        *dst++ = *src++;
        len--;
    }
    return dst0;
}

/* @draft 0x126800 us memmove
   WHAT IT DOES: Copies length bytes from src to dst, correct for overlapping blocks.
   HOW: a destructive overlap (src below dst, ranges crossing) is copied backwards, else forwards; 8 or more bytes with matching alignment move four words per step after aligning with bytes, mismatched alignment assembles words from bytes.
   NOTE: size is exact (992), 125 of 248 words differ, all from one allocation choice: retail keeps wsrc in a2 and wdst in a3 in every word loop, here wdst gets a2 and wsrc a3 (cause not found; declaration order does not change it). The source follows the library's line table (libc.a memmove.o with -g): do_rcopy/do_copy with `goto copy_with_byte`, wdst/wsrc as long pointers, len0 unsigned for the `< 8` test, rcopy returns dst0 + len0. The do_copy/do_rcopy bodies are always_inline because the 3.3 inliner refuses them.
   WAITS: no
   entry: dst, src, len; exit: the destination (the end of it after a backward copy) */
void *memmove(void *dst, const void *src, size_t len)
{
    if (src < dst && dst < (const char *)src + len)
        return do_rcopy((char *)dst, (const char *)src, len);
    return do_copy((char *)dst, (const char *)src, len);
}
