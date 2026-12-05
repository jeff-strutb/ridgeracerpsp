/* @cflags: -fno-builtin */
/* newlib libc/locale/locale.c: the C locale only. */
#include <limits.h>
#include <locale.h>
#include <string.h>
#include <reent.h>

int __mb_cur_max = 1;

int __nlocale_changed = 0;
int __mlocale_changed = 0;
char *_PathLocale = 0;

static const struct lconv lconv = {
    ".", "", "", "", "", "", "", "", "", "", CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
    CHAR_MAX, CHAR_MAX,
};

static char *charset = "ISO-8859-1";

char __lc_ctype[12] = "C";

/* @implements 0x12ddc8 us _setlocale_r
   WHAT IT DOES: Selects a locale; only "C" and "" (the same) exist.
   HOW: a null locale just reports "C"; a name other than "C" or "" fails; otherwise the category and name are recorded in the reent block.
   WAITS: no
   entry: p, category, locale; exit: "C", or null for an unknown locale */
char *_setlocale_r(struct _reent *p, int category, const char *locale)
{
    if (locale) {
        if (strcmp(locale, "C") && strcmp(locale, ""))
            return 0;
        p->_current_category = category;
        p->_current_locale = locale;
    }
    return "C";
}

/* @implements 0x12de5c us __locale_charset
   WHAT IT DOES: Name of the character set of the current locale.
   HOW: returns the static charset string pointer ("ISO-8859-1").
   WAITS: no
   entry: none; exit: the name */
char *__locale_charset(void)
{
    return charset;
}

/* @implements 0x12de68 us _localeconv_r
   WHAT IT DOES: The numeric formatting conventions of the C locale.
   HOW: returns the address of the static lconv table.
   WAITS: no
   entry: data (unused); exit: the table */
struct lconv *_localeconv_r(struct _reent *data)
{
    return (struct lconv *)&lconv;
}

/* @implements 0x12de74 us setlocale
   WHAT IT DOES: _setlocale_r on the current reent block.
   HOW: _setlocale_r (_REENT, category, locale).
   WAITS: no
   entry: category, locale; exit: as _setlocale_r */
char *setlocale(int category, const char *locale)
{
    return _setlocale_r(_REENT, category, locale);
}

/* @implements 0x12dea0 us localeconv
   WHAT IT DOES: _localeconv_r on the current reent block.
   HOW: _localeconv_r (_REENT).
   WAITS: no
   entry: none; exit: the table */
struct lconv *localeconv(void)
{
    return _localeconv_r(_REENT);
}
