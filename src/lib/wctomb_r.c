/* newlib libc/stdlib/wctomb_r.c (1.12): _wctomb_r, the character set picked by __lc_ctype. */
#include <reent.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

extern char __lc_ctype[12];

#define _issjis1(c) (((c) >= 0x81 && (c) <= 0x9f) || ((c) >= 0xe0 && (c) <= 0xef))
#define _issjis2(c) (((c) >= 0x40 && (c) <= 0x7e) || ((c) >= 0x80 && (c) <= 0xfc))
#define _iseucjp(a) ((a) > 0xa0 && (a) != 0xff)
#define _isjis(c) (((c) >= 0x21 && (c) <= 0x7e))
#define ESC_CHAR 0x1b

/* @implements 0x12b610 us _wctomb_r
   WHAT IT DOES: Converts a wide character to its multibyte form in the character set named by __lc_ctype ("C" and other one letter names: one byte; C-UTF-8: 1 to 6 bytes; C-SJIS and C-EUCJP: 1 or 2 bytes; C-JIS: 1 or 2 bytes with ESC shifts kept in the state).
   HOW: a chain of strcmp on the set name; each set writes the bytes into s and returns the count, or -1 for an unencodable character; s null asks whether the set keeps state.
   WAITS: no
   entry: r, s, _wchar, state; exit: bytes written, or -1 */
int _wctomb_r(struct _reent *r, char *s, wchar_t _wchar, mbstate_t *state)
{
    wchar_t wchar = _wchar;

    if (strlen(__lc_ctype) <= 1) {
        /* fall-through */
    } else if (!strcmp(__lc_ctype, "C-UTF-8")) {
        if (s == NULL)
            return 0;
        if (wchar <= 0x7f) {
            *s = wchar;
            return 1;
        }
        if (wchar >= 0x80 && wchar <= 0x7ff) {
            *s++ = 0xc0 | ((wchar & 0x7c0) >> 6);
            *s = 0x80 | (wchar & 0x3f);
            return 2;
        }
        if (wchar >= 0x800 && wchar <= 0xffff) {
            if (wchar >= 0xd800 && wchar <= 0xdfff)
                return -1;
            *s++ = 0xe0 | ((wchar & 0xf000) >> 12);
            *s++ = 0x80 | ((wchar & 0xfc0) >> 6);
            *s = 0x80 | (wchar & 0x3f);
            return 3;
        }
        if (wchar >= 0x10000 && wchar <= 0x1fffff) {
            *s++ = 0xf0 | ((wchar & 0x1c0000) >> 18);
            *s++ = 0x80 | ((wchar & 0x3f000) >> 12);
            *s++ = 0x80 | ((wchar & 0xfc0) >> 6);
            *s = 0x80 | (wchar & 0x3f);
            return 4;
        }
        if (wchar >= 0x200000 && wchar <= 0x3ffffff) {
            *s++ = 0xf8 | ((wchar & 0x3000000) >> 24);
            *s++ = 0x80 | ((wchar & 0xfc0000) >> 18);
            *s++ = 0x80 | ((wchar & 0x3f000) >> 12);
            *s++ = 0x80 | ((wchar & 0xfc0) >> 6);
            *s = 0x80 | (wchar & 0x3f);
            return 5;
        }
        if (wchar >= 0x4000000 && wchar <= 0x7fffffff) {
            *s++ = 0xfc | ((wchar & 0x40000000) >> 30);
            *s++ = 0x80 | ((wchar & 0x3f000000) >> 24);
            *s++ = 0x80 | ((wchar & 0xfc0000) >> 18);
            *s++ = 0x80 | ((wchar & 0x3f000) >> 12);
            *s++ = 0x80 | ((wchar & 0xfc0) >> 6);
            *s = 0x80 | (wchar & 0x3f);
            return 6;
        }
        return -1;
    } else if (!strcmp(__lc_ctype, "C-SJIS")) {
        unsigned char char2 = (unsigned char)wchar;
        unsigned char char1 = (unsigned char)(wchar >> 8);

        if (s == NULL)
            return 0;
        if (char1 != 0x00) {
            if (_issjis1(char1) && _issjis2(char2)) {
                *s++ = (char)char1;
                *s = (char)char2;
                return 2;
            } else
                return -1;
        }
    } else if (!strcmp(__lc_ctype, "C-EUCJP")) {
        unsigned char char2 = (unsigned char)wchar;
        unsigned char char1 = (unsigned char)(wchar >> 8);

        if (s == NULL)
            return 0;
        if (char1 != 0x00) {
            if (_iseucjp(char1) && _iseucjp(char2)) {
                *s++ = (char)char1;
                *s = (char)char2;
                return 2;
            } else
                return -1;
        }
    } else if (!strcmp(__lc_ctype, "C-JIS")) {
        int cnt = 0;
        unsigned char char2 = (unsigned char)wchar;
        unsigned char char1 = (unsigned char)(wchar >> 8);

        if (s == NULL)
            return 1;
        if (char1 != 0x00) {
            if (_isjis(char1) && _isjis(char2)) {
                if (state->__count == 0) {
                    state->__count = 1;
                    *s++ = ESC_CHAR;
                    *s++ = '$';
                    *s++ = 'B';
                    cnt = 3;
                }
                *s++ = (char)char1;
                *s = (char)char2;
                return cnt + 2;
            }
            return -1;
        } else {
            if (state->__count != 0) {
                state->__count = 0;
                *s++ = ESC_CHAR;
                *s++ = '(';
                *s++ = 'B';
                cnt = 3;
            }
            *s = (char)char2;
            return cnt + 1;
        }
    }

    if (s == NULL)
        return 0;
    *s = (char)wchar;
    return 1;
}
