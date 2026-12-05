/* PSP libc libc/machine/mips strcmp: two characters per step when both strings are halfword aligned. */
#include <string.h>

/* @implements 0x127f50 us strcmp
   WHAT IT DOES: Compares two strings; the difference of the first differing bytes (as unsigned chars).
   HOW: when both strings are halfword aligned two characters are compared per step, else bytewise.
   WAITS: no
   entry: s1, s2; exit: <0, 0, >0 */
int strcmp(const char *s1, const char *s2)
{
    const unsigned char *us1 = (const unsigned char *)s1;
    const unsigned char *us2 = (const unsigned char *)s2;
    unsigned char c1a, c1b;
    unsigned char c2a, c2b;

    if ((((unsigned long)s1 | (unsigned long)s2) & 1) == 0) {
        c1a = *us1;
        do {
            c2a = *us2;
            us1 += 2;
            if (c1a == 0)
                goto done;
            c1b = us1[-1];
            if (c1a != c2a)
                goto done;
            c2b = us2[1];
            us2 += 2;
            if (c1b == 0)
                break;
            c1a = *us1;
        } while (c1b == c2b);
        return c1b - c2b;
    }

    do {
        c1a = *us1++;
        c2a = *us2++;
    } while (c1a != 0 && c1a == c2a);
done:
    return c1a - c2a;
}
