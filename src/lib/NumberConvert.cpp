/* The string to number converters of the number parsing support (retail 0x151af0 to 0x151e00):
   the integer conversions over the C library's strtol family. Each takes the text, where to
   store the value, the stream's error state word (failbit 4 is set when the text is not a
   number or the value is out of range) and the base. The floating point ones that follow in
   the object file are in src/system/NumberConvertFloat.cpp. */

/* The C library: strtol, strtoul, strtoll, strtoull. */
extern "C" {
long strtol(const char *s, char **end, int base);
unsigned long strtoul(const char *s, char **end, int base);
long long strtoll(const char *s, char **end, int base);
unsigned long long strtoull(const char *s, char **end, int base);
double strtod(const char *s, char **end);
char *setlocale(int category, const char *locale);
char *strdup(const char *s);
int sscanf(const char *s, const char *fmt, ...);
void free(void *p);
}

/* The C library's reentrancy block; its first word is errno. */
struct Reent {
    int err;
};
extern "C" int *__errno(void);

enum { ERR_FAILBIT = 4, ERR_RANGE = 34 };

/* @implements 0x151af0 us ConvertSigned32
   WHAT IT DOES: Converts the text to a long and stores it, unless the error state already
   has the fail bit; the fail bit is set when no digits were read, text is left over, or the
   value was out of range (errno 34).
   HOW: clears errno, calls strtol with the base, checks the end pointer, the left over text
   and errno.
   WAITS: no
   entry: text, where to store the value, error state word, an unused word, base;
   exit: *value or *err written */
extern "C" void ConvertSigned32(const char *s, long *value, int *err, int unused, int base)
{
    char *end;
    long r;

    if (*err & ERR_FAILBIT)
        return;
    *__errno() = 0;
    r = strtol(s, &end, base);
    if (end == s || *end != 0) {
        *err |= ERR_FAILBIT;
        return;
    }
    if (*__errno() == ERR_RANGE) {
        *err |= ERR_FAILBIT;
        return;
    }
    *value = r;
}

/* @implements 0x151ba8 us ConvertUnsigned32
   WHAT IT DOES: Converts the text to an unsigned long and stores it, unless the error state already
   has the fail bit; the fail bit is set when no digits were read, text is left over, or the
   value was out of range (errno 34).
   HOW: clears errno, calls strtol with the base, checks the end pointer, the left over text
   and errno.
   WAITS: no
   entry: text, where to store the value, error state word, an unused word, base;
   exit: *value or *err written */
extern "C" void ConvertUnsigned32(const char *s, unsigned long *value, int *err, int unused, int base)
{
    char *end;
    unsigned long r;

    if (*err & ERR_FAILBIT)
        return;
    *__errno() = 0;
    r = strtoul(s, &end, base);
    if (end == s || *end != 0) {
        *err |= ERR_FAILBIT;
        return;
    }
    if (*__errno() == ERR_RANGE) {
        *err |= ERR_FAILBIT;
        return;
    }
    *value = r;
}

/* @implements 0x151c60 us ConvertSigned64
   WHAT IT DOES: Converts the text to a long long and stores it, unless the error state already
   has the fail bit; the fail bit is set when no digits were read, text is left over, or the
   value was out of range (errno 34).
   HOW: clears errno, calls strtol with the base, checks the end pointer, the left over text
   and errno.
   WAITS: no
   entry: text, where to store the value, error state word, an unused word, base;
   exit: *value or *err written */
extern "C" void ConvertSigned64(const char *s, long long *value, int *err, int unused, int base)
{
    char *end;
    long long r;

    if (*err & ERR_FAILBIT)
        return;
    *__errno() = 0;
    r = strtoll(s, &end, base);
    if (end == s || *end != 0) {
        *err |= ERR_FAILBIT;
        return;
    }
    if (*__errno() == ERR_RANGE) {
        *err |= ERR_FAILBIT;
        return;
    }
    *value = r;
}

/* @implements 0x151d30 us ConvertUnsigned64
   WHAT IT DOES: Converts the text to an unsigned long long and stores it, unless the error state already
   has the fail bit; the fail bit is set when no digits were read, text is left over, or the
   value was out of range (errno 34).
   HOW: clears errno, calls strtol with the base, checks the end pointer, the left over text
   and errno.
   WAITS: no
   entry: text, where to store the value, error state word, an unused word, base;
   exit: *value or *err written */
extern "C" void ConvertUnsigned64(const char *s, unsigned long long *value, int *err, int unused, int base)
{
    char *end;
    unsigned long long r;

    if (*err & ERR_FAILBIT)
        return;
    *__errno() = 0;
    r = strtoull(s, &end, base);
    if (end == s || *end != 0) {
        *err |= ERR_FAILBIT;
        return;
    }
    if (*__errno() == ERR_RANGE) {
        *err |= ERR_FAILBIT;
        return;
    }
    *value = r;
}

/* The largest float (numeric_limits<float>::max()). */
static inline float FloatMax(void)
{
    return __FLT_MAX__;
}

/* @draft 0x151e00 us ConvertFloat
   WHAT IT DOES: Converts the text to a float and stores it, unless the error state already
   has the fail bit; the fail bit is set when no digits were read, text is left over, or the
   value was out of range (its size is over the largest float).
   HOW: the text is in the "C" locale's format: the current locale name is saved with strdup,
   the locale set to "C", errno cleared, strtod run and the result narrowed. A magnitude over
   the largest float sets errno 34, then the checks of the integer converters apply. The
   saved locale is put back and freed on every path.
   WAITS: no
   DRAFT: 4 words differ. After strtod, retail moves the result to the arguments of the narrowing
   call first (a0,a1 = v0,v1) and the copies to the kept pair (s0,s1) after; ours copies the kept
   pair first. The absolute value (`d >= 0 ? d : -d`, __gedf2 and an out of line __negdf2
   that overwrites d) is retail's; the source shape that changes the order of the two post
   call register copies is not found.
   entry: text, where to store the value, error state word; exit: *value or *err written */
extern "C" void ConvertFloat(const char *s, float *value, int *err)
{
    char *end;

    if (*err & ERR_FAILBIT)
        return;
    char *saved = strdup(setlocale(0, 0));
    setlocale(0, "C");
    *__errno() = 0;
    double d = strtod(s, &end);
    float f = d;
    d = d >= 0 ? d : -d;
    if (d > FloatMax())
        *__errno() = ERR_RANGE;
    if (end == s || *end != 0)
        *err |= ERR_FAILBIT;
    else if (*__errno() == ERR_RANGE)
        *err |= ERR_FAILBIT;
    else
        *value = f;
    setlocale(0, saved);
    free(saved);
}

/* @implements 0x151f84 us ConvertDouble
   WHAT IT DOES: Converts the text to a double and stores it, unless the error state already
   has the fail bit; the fail bit is set when no digits were read, text is left over, or the
   value was out of range (errno 34).
   HOW: the text is in the "C" locale's format: the current locale name is saved with strdup,
   the locale set to "C", errno cleared, strtod run, then the checks of the integer converters;
   the saved locale is put back and freed on every path.
   WAITS: no
   entry: text, where to store the value, error state word; exit: *value or *err written */
extern "C" void ConvertDouble(const char *s, double *value, int *err)
{
    char *end;
    double r;

    if (*err & ERR_FAILBIT)
        return;
    char *saved = strdup(setlocale(0, 0));
    setlocale(0, "C");
    *__errno() = 0;
    r = strtod(s, &end);
    if (end == s || *end != 0)
        *err |= ERR_FAILBIT;
    else if (*__errno() == ERR_RANGE)
        *err |= ERR_FAILBIT;
    else
        *value = r;
    setlocale(0, saved);
    free(saved);
}

/* @implements 0x152090 us ConvertLongDouble
   WHAT IT DOES: Converts the text to a double and stores it, unless the error state already
   has the fail bit; the fail bit is set when sscanf reads nothing or fails, or the value
   was out of range (errno 34).
   HOW: the text is in the "C" locale's format: the current locale name is saved with strdup,
   the locale set to "C", errno cleared, sscanf run with the format of a long double, and
   the saved locale put back and freed.
   WAITS: no
   entry: text, where to store the value, error state word; exit: *value or *err written */
extern "C" void ConvertLongDouble(const char *s, double *value, int *err)
{
    double d;

    if (*err & ERR_FAILBIT)
        return;
    char *saved = strdup(setlocale(0, 0));
    setlocale(0, "C");
    *__errno() = 0;
    int n = sscanf(s, "%Lf", &d);
    if (*__errno() == ERR_RANGE)
        n = 0;
    if (n == 0)
        *err |= ERR_FAILBIT;
    else if (n == -1)
        *err |= ERR_FAILBIT;
    else
        *value = d;
    setlocale(0, saved);
    free(saved);
}
