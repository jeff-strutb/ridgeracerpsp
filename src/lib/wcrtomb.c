/* newlib libc/stdlib/wcrtomb.c: _wcrtomb_r, wcrtomb. */
#include <reent.h>
#include <newlib.h>
#include <wchar.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

extern int _wctomb_r(struct _reent *, char *, wchar_t, mbstate_t *);

/* @implements 0x12b3d8 us _wcrtomb_r
   WHAT IT DOES: Converts one wide character to its multibyte form.
   HOW: _wctomb_r into s (or a scratch buffer when s is null, with wide char 0); on -1 clears the shift state, sets EILSEQ and returns (size_t) -1.
   WAITS: no
   entry: ptr, s, wc, ps; exit: bytes written, or (size_t) -1 */
size_t _wcrtomb_r(struct _reent *ptr, char *s, wchar_t wc, mbstate_t *ps)
{
    int retval = 0;
    char buf[MB_LEN_MAX];

    if (s == NULL)
        retval = _wctomb_r(ptr, buf, L'\0', ps);
    else
        retval = _wctomb_r(ptr, s, wc, ps);

    if (retval == -1) {
        ps->__count = 0;
        ptr->_errno = EILSEQ;
        return (size_t)(-1);
    } else
        return (size_t)retval;
}

/* @implements 0x12b444 us wcrtomb
   WHAT IT DOES: _wcrtomb_r on the current reent block.
   HOW: _wcrtomb_r (_REENT, s, wc, ps).
   WAITS: no
   entry: s, wc, ps; exit: as _wcrtomb_r */
size_t wcrtomb(char *s, wchar_t wc, mbstate_t *ps)
{
    return _wcrtomb_r(_REENT, s, wc, ps);
}
