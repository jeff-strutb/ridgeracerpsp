/* newlib libc/stdlib/mbrtowc.c: _mbrtowc_r, mbrtowc. */
#include <reent.h>
#include <stdlib.h>
#include <wchar.h>
#include <errno.h>


/* @implements 0x16d950 us _mbrtowc_r
   WHAT IT DOES: Converts one multibyte character to a wide character.
   HOW: a null source means "" with length 1 and no output; _mbtowc_r does the work; on -1 the shift state count is cleared, EILSEQ set and (size_t) -1 returned.
   WAITS: no
   entry: ptr, pwc, s, n, ps; exit: bytes used, or (size_t) -1 */
size_t _mbrtowc_r(struct _reent *ptr, wchar_t *pwc, const char *s, size_t n, mbstate_t *ps)
{
    int retval = 0;

    if (s == NULL)
        retval = _mbtowc_r(ptr, NULL, "", 1, ps);
    else
        retval = _mbtowc_r(ptr, pwc, s, n, ps);

    if (retval == -1) {
        ps->__count = 0;
        ptr->_errno = EILSEQ;
        return (size_t)(-1);
    } else
        return (size_t)retval;
}

/* @implements 0x16d9c4 us mbrtowc
   WHAT IT DOES: _mbrtowc_r on the current reent block.
   HOW: _mbrtowc_r (_REENT, pwc, s, n, ps).
   WAITS: no
   entry: pwc, s, n, ps; exit: as _mbrtowc_r */
size_t mbrtowc(wchar_t *pwc, const char *s, size_t n, mbstate_t *ps)
{
    return _mbrtowc_r(_REENT, pwc, s, n, ps);
}
