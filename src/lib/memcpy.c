/* PSP libc memcpy (libc/machine/mips): 16 bytes per step when both pointers are word aligned, words assembled from bytes otherwise. */
#include <string.h>

/* @implements 0x12668c us memcpy
   WHAT IT DOES: Copies n bytes from src to dst (blocks must not overlap); returns dst.
   HOW: both pointers word aligned: four words per step, then single words, then bytes; otherwise words are assembled from four byte loads and stored as four byte stores through rotates.
   WAITS: no
   entry: dst0, src0, len0; exit: dst0 */
void *memcpy(void *dst0, const void *src0, size_t len0)
{
    char *dst = dst0;
    const char *src = src0;
    unsigned int *aligned_dst;
    const unsigned int *aligned_src;
    int len = len0;
    int iter;

    if (!(((unsigned long)src | (unsigned long)dst) & 3)) {
        iter = (unsigned int)len >> 4;
        aligned_src = (const unsigned int *)src;
        len = (unsigned int)len & 15;
        aligned_dst = (unsigned int *)dst;
        while (iter) {
            unsigned int tmp0 = aligned_src[0];
            unsigned int tmp1 = aligned_src[1];
            unsigned int tmp2 = aligned_src[2];
            unsigned int tmp3 = aligned_src[3];
            iter--;
            aligned_dst[0] = tmp0;
            aligned_src += 4;
            aligned_dst[1] = tmp1;
            aligned_dst[2] = tmp2;
            aligned_dst[3] = tmp3;
            aligned_dst += 4;
        }
        iter = (unsigned int)len >> 2;
        len = (unsigned int)len & 3;
        while (iter) {
            *aligned_dst++ = *aligned_src++;
            iter--;
        }
        dst = (char *)aligned_dst;
        src = (const char *)aligned_src;
        while (len > 0) {
            *dst++ = *src++;
            len--;
        }
    } else {
        const unsigned char *int_src = (const unsigned char *)src;
        unsigned char *int_dst = (unsigned char *)dst;
        unsigned int tmp;

        iter = len / 4;
        len -= iter * 4;
        while (iter) {
            iter--;
            __asm__ volatile(
                ".set push\n\t.set noat\n\t"
                "lbu %0, 3(%1)\n\tsll %0, %0, 8\n\t"
                "lbu $1, 2(%1)\n\tor %0, %0, $1\n\tsll %0, %0, 8\n\t"
                "lbu $1, 1(%1)\n\tor %0, %0, $1\n\tsll %0, %0, 8\n\t"
                "lbu $1, 0(%1)\n\tor %0, %0, $1\n\t"
                ".set pop"
                : "=&r"(tmp)
                : "r"(int_src));
            int_src += 4;
            __asm__ volatile(
                "sb %0, 0(%1)\n\trotr %0, %0, 8\n\t"
                "sb %0, 1(%1)\n\trotr %0, %0, 8\n\t"
                "sb %0, 2(%1)\n\trotr %0, %0, 8\n\t"
                "sb %0, 3(%1)\n\trotr %0, %0, 8"
                : "+r"(tmp)
                : "r"(int_dst));
            int_dst += 4;
        }
        dst = (char *)int_dst;
        src = (const char *)int_src;
        while (len > 0) {
            *dst++ = *src++;
            len--;
        }
    }

    return dst0;
}
