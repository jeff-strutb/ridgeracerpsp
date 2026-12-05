/* The newlib wcsrtombs (retail 0x12b478 to 0x12b5d4): wide string to multibyte string. */

struct _reent {
    int _errno;
};

typedef struct {
    int __count;
    unsigned int __wch;
} mbstate_t;

extern struct _reent *_impure_ptr;

int _wcrtomb_r(struct _reent *r, char *s, int wc, mbstate_t *ps);

/* @draft 0x12b478 us _wcsrtombs_r
   NOTE: structure and size differ only in register allocation (348 bytes retail, 336 ours): retail
   ranks len, pwcs, count, wch into s2..s5 in that order, ours count, wch, len, pwcs. Not explained.
   WHAT IT DOES: C wcsrtombs: converts a wide string to bytes, at most len of them, one character
   at a time through _wcrtomb_r; *src is advanced (or set to 0 at the end of the string).
   HOW: a null dst means unlimited length (nothing is stored); a character that does not fit has
   its conversion state put back and ends the loop; an invalid one sets errno = EILSEQ (138).
   WAITS: no
   entry: r = reent, dst, src, len, ps; exit: bytes written (not counting the terminator) or -1 */
unsigned int _wcsrtombs_r(struct _reent *r, char *dst, const int **src, unsigned int len, mbstate_t *ps)
{
    char *ptr = dst;
    char buff[10];
    int *pwcs;
    unsigned int n;
    int i;

    if (dst == 0)
        len = (unsigned int)-1;

    n = 0;
    pwcs = (int *)(*src);

    while (n < len) {
        int count = ps->__count;
        unsigned int wch = ps->__wch;
        int bytes = _wcrtomb_r(r, buff, *pwcs, ps);
        if (bytes == -1) {
            r->_errno = 138;
            ps->__count = 0;
            return (unsigned int)-1;
        }
        if (n + bytes <= len) {
            n += bytes;
            if (dst) {
                for (i = 0; i < bytes; ++i)
                    *ptr++ = buff[i];
                ++(*src);
            }
            if (*pwcs++ == 0x00) {
                if (dst)
                    *src = 0;
                ps->__count = 0;
                return n - 1;
            }
        } else {
            ps->__count = count;
            ps->__wch = wch;
            len = 0;
        }
    }

    return n;
}

/* @implements 0x12b5d4 us wcsrtombs
   WHAT IT DOES: C wcsrtombs with the global reent.
   HOW: _wcsrtombs_r(_impure_ptr, ...).
   WAITS: no
   entry: dst, src, len, ps; exit: as _wcsrtombs_r */
unsigned int wcsrtombs(char *dst, const int **src, unsigned int len, mbstate_t *ps)
{
    return _wcsrtombs_r(_impure_ptr, dst, src, len, ps);
}
