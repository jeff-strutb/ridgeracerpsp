/* PSP libc memmove: do_copy (forward) and do_rcopy (backward), word copies with a byte assembling path for mismatched alignment. */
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

static inline __attribute__((always_inline)) char *do_rcopy(char *dst0, const char *src0, int len0)
{
    char *dst = dst0 + len0;
    const char *src = src0 + len0;
    char *res = dst;
    unsigned int *wdst;
    const unsigned int *wsrc;
    int len = len0;
    int lc;
    int ofs;
    unsigned int tmp;

    if (len >= 8) {
        if (!(((unsigned long)src ^ (unsigned long)dst) & 3)) {
            ofs = (unsigned long)src & 3;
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
            wdst = (unsigned int *)dst;
            wsrc = (const unsigned int *)src;
            len = (unsigned int)len & 15;
            if (lc) {
                do {
                    unsigned int tmp0, tmp1, tmp2, tmp3;
                    wsrc -= 4;
                    tmp0 = wsrc[0];
                    tmp1 = wsrc[1];
                    tmp2 = wsrc[2];
                    tmp3 = wsrc[3];
                    wdst -= 4;
                    lc--;
                    wdst[0] = tmp0;
                    wdst[1] = tmp1;
                    wdst[2] = tmp2;
                    wdst[3] = tmp3;
                } while (lc);
            }
            lc = (unsigned int)len >> 2;
            len = (unsigned int)len & 3;
            if (lc) {
                do {
                    wsrc--;
                    tmp = *wsrc;
                    wdst--;
                    lc--;
                    *wdst = tmp;
                } while (lc);
            }
            dst = (char *)wdst;
            src = (const char *)wsrc;
        } else {
            lc = len / 4;
            len -= lc * 4;
            if (lc) {
                do {
                    src -= 4;
                    dst -= 4;
                    LOAD_WORD_FROM_BYTES(tmp, src);
                    STORE_WORD_AS_BYTES(tmp, dst);
                } while (--lc);
            }
        }
    }
    while (len > 0) {
        *--dst = *--src;
        len--;
    }
    return res;
}

static inline __attribute__((always_inline)) char *do_copy(char *dst0, const char *src0, int len0)
{
    char *dst = dst0;
    const char *src = src0;
    char *res = dst0;
    unsigned int *wdst;
    const unsigned int *wsrc;
    int len = len0;
    int lc;
    int ofs;
    unsigned int tmp;

    if (len >= 8) {
        if (!(((unsigned long)src ^ (unsigned long)dst) & 3)) {
            ofs = (unsigned long)src & 3;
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
            wdst = (unsigned int *)dst;
            wsrc = (const unsigned int *)src;
            len = (unsigned int)len & 15;
            if (lc) {
                do {
                    unsigned int tmp0, tmp1, tmp2, tmp3;
                    tmp0 = wsrc[0];
                    tmp1 = wsrc[1];
                    tmp2 = wsrc[2];
                    tmp3 = wsrc[3];
                    lc--;
                    wdst[0] = tmp0;
                    wsrc += 4;
                    wdst[1] = tmp1;
                    wdst[2] = tmp2;
                    wdst[3] = tmp3;
                    wdst += 4;
                } while (lc);
            }
            lc = (unsigned int)len >> 2;
            len = (unsigned int)len & 3;
            if (lc) {
                do {
                    tmp = *wsrc;
                    lc--;
                    wsrc++;
                    *wdst = tmp;
                    wdst++;
                } while (lc);
            }
            dst = (char *)wdst;
            src = (const char *)wsrc;
        } else {
            lc = len / 4;
            len -= lc * 4;
            if (lc) {
                do {
                    LOAD_WORD_FROM_BYTES(tmp, src);
                    src += 4;
                    STORE_WORD_AS_BYTES(tmp, dst);
                    dst += 4;
                } while (--lc);
            }
        }
    }
    while (len > 0) {
        *dst++ = *src++;
        len--;
    }
    return res;
}

/* @draft 0x126800 us memmove
   WHAT IT DOES: Copies length bytes from src to dst, correct for overlapping blocks.
   HOW: a destructive overlap (src below dst, ranges crossing) is copied backwards, else forwards; 8 or more bytes with matching alignment move four words per step after aligning with bytes, mismatched alignment assembles words from bytes.
   NOTE: 876 bytes against 992, 233 of 248 words differ. The structure is retail's (backward and forward copies inlined, switch on the 1-3 alignment bytes, 16 and 4 byte word loops, asm assembling loop), but retail keeps wsrc/wdst in registers separate from src/dst, aligns the forward word loops and both byte loops to 32 bytes with nops (probably a loop alignment option, not tried), and returns dst + len after a backward copy; the register choices are not reproduced. The do_copy/do_rcopy bodies are always_inline because the 3.3 inliner refuses them.
   WAITS: no
   entry: dst, src, len; exit: the destination (the end of it after a backward copy) */
void *memmove(void *dst, const void *src, size_t len)
{
    if (src < dst && dst < (const char *)src + len)
        return do_rcopy((char *)dst, (const char *)src, len);
    return do_copy((char *)dst, (const char *)src, len);
}
