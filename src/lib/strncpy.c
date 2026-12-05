/* PSP libc libc/machine/mips strncpy: four characters per step, then a zero pad of the rest. */
#include <string.h>

/* @draft 0x128190 us strncpy
   WHAT IT DOES: Copies at most count characters of src to dst, padding the rest of count with NULs; returns dst.
   HOW: while 4 or more remain, loads and stores four characters per step and stops at the first NUL; the remaining 0-3 are copied bytewise; the pad is written bytes up to alignment, then 16, 8, 4, 2, 1 byte stores.
   NOTE: 8/98 words differ, all in the 16 byte zero-store loop: retail adds 16 to the pointer before the four stores (sw -16..-4(v1), the last in the branch delay slot); here the add is the last insn and the stores use 0..12; the source form that puts the biv increment first was not found.
   WAITS: no
   entry: dst0, src0, count; exit: dst0 */
char *strncpy(char *dst0, const char *src0, size_t count)
{
    char *dst = dst0;
    char *dst_end;
    char *end;
    const char *src = src0;
    unsigned char ch0, ch1;
    unsigned char ch2, ch3;
    unsigned char ch;
    size_t odd_bytes;
    size_t long_count;

    if (count >= 4) {
        odd_bytes = count & 3;
        long_count = count - odd_bytes;
        do {
            ch0 = src[0];
            ch1 = src[1];
            ch2 = src[2];
            ch3 = src[3];
            long_count -= 4;
            src += 4;
            dst[0] = ch0;
            if (!ch0)
                goto nul0;
            dst[1] = ch1;
            if (!ch1)
                goto nul1;
            dst[2] = ch2;
            if (!ch2)
                goto nul2;
            dst[3] = ch3;
            if (!ch3)
                goto nul3;
            dst += 4;
        } while (long_count);
        count = odd_bytes;
    }

    end = dst + count;
    if (dst != end) {
        do {
            ch = *src++;
            *dst++ = ch;
            if (ch == 0)
                goto tailpad;
        } while (dst != end);
    }
    return dst0;

tailpad:
    dst_end = end;
    while (dst != dst_end)
        *dst++ = 0;
    return dst0;

nul0:
    long_count++;
    dst--;
nul1:
    long_count++;
    dst--;
nul2:
    long_count++;
    dst--;
nul3:
    count = long_count + odd_bytes;
    dst += 4;
    {
        while (count && ((unsigned long)dst & 3)) {
            *dst++ = 0;
            count--;
        }
        while (count >= 16) {
            ((unsigned long *)dst)[0] = 0;
            ((unsigned long *)dst)[1] = 0;
            ((unsigned long *)dst)[2] = 0;
            ((unsigned long *)dst)[3] = 0;
            dst += 16;
            count -= 16;
        }
        if (count >= 8) {
            ((unsigned long *)dst)[0] = 0;
            ((unsigned long *)dst)[1] = 0;
            dst += 8;
            count -= 8;
        }
        if (count >= 4) {
            *(unsigned long *)dst = 0;
            dst += 4;
            count -= 4;
        }
        if (count >= 2) {
            *(unsigned short *)dst = 0;
            dst += 2;
            count -= 2;
        }
        if (count)
            *dst = 0;
    }
    return dst0;
}
