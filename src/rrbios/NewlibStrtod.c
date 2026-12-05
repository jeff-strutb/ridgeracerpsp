/* The newlib strtod entry points (retail 0x125954, 0x12937c, 0x1293a8): the non-reentrant
   wrappers over _strtod_r. */

struct _reent;
extern struct _reent *_impure_ptr;

double _strtod_r(struct _reent *r, const char *s, char **ptr);
double strtod(const char *s, char **ptr);

/* @implements 0x125954 us atof
   WHAT IT DOES: C atof: string to double.
   HOW: strtod(s, 0).
   WAITS: no
   entry: s; exit: the double */
double atof(const char *s)
{
    return strtod(s, 0);
}

/* @implements 0x12937c us strtod
   WHAT IT DOES: C strtod with the global reent.
   HOW: _strtod_r(_impure_ptr, ...).
   WAITS: no
   entry: s, ptr; exit: the double */
double strtod(const char *s, char **ptr)
{
    return _strtod_r(_impure_ptr, s, ptr);
}

/* @implements 0x1293a8 us strtof
   WHAT IT DOES: C strtof: string to float.
   HOW: _strtod_r, narrowed to float.
   WAITS: no
   entry: s, ptr; exit: the float */
float strtof(const char *s, char **ptr)
{
    return (float)_strtod_r(_impure_ptr, s, ptr);
}
