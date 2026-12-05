/* newlib libc/machine/mips strcmp. */
#include <string.h>

/* @draft 0x127f50 us strcmp
   NOTE: retail is 116 bytes: a halfword unrolled loop (c1a, c2a, then c1b = us1[-1], c2b = us2[1]) and a byte loop with the pointer compares done as sltu/xor/sltiu/and; the structures tried here compile to 176 bytes; cause not found.
   WHAT IT DOES: Compares two strings; the difference of the first differing bytes (as unsigned chars).
   HOW: when both strings are halfword aligned two characters are compared per step, else bytewise.
   WAITS: no
   entry: s1, s2; exit: <0, 0, >0 */
int strcmp(const char *s1, const char *s2)
{
    const unsigned char *us1 = (const unsigned char *)s1;
    const unsigned char *us2 = (const unsigned char *)s2;
    unsigned char c1a, c1b, c2a, c2b;

    if (!(((unsigned long)s1 | (unsigned long)s2) & 1)) {
        do {
            c1a = us1[0];
            c2a = us2[0];
            if (c1a == 0)
                return c1a - c2a;
            us1 += 2;
            if (c1a != c2a)
                return c1a - c2a;
            c1b = us1[-1];
            c2b = us2[1];
            if (c1b == 0)
                return c1b - c2b;
            us2 += 2;
        } while (c1b == c2b);
        return c1b - c2b;
    }
    while (*s1 != '\0' && *s1 == *s2) {
        s1++;
        s2++;
    }
    return (*(unsigned char *)s1) - (*(unsigned char *)s2);
}
