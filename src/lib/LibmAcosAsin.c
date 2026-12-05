/* The newlib acos and asin wrappers (retail 0x11c448, 0x11c590): the C entry points that call
   the fdlibm kernels and map out of range arguments to errno = EDOM. */

struct exception {
    int type;
    char *name;
    double arg1;
    double arg2;
    double retval;
    int err;
};

extern int _LIB_VERSION;
double __ieee754_acos(double x);
double __ieee754_asin(double x);
double fabs(double x);
int isnan(double x);
int matherr(struct exception *e);
int *__errno(void);

#define errno (*__errno())

/* @draft 0x11c448 us acos
   NOTE: retail is 328 bytes with one shared errno = EDOM store (two __errno calls in all); ours is
   360 with three call sites, and loads _LIB_VERSION into s4 via lui s4. Source shape not found.
   WHAT IT DOES: C acos: arc cosine, with errno = EDOM for |x| > 1.
   HOW: newlib w_acos: calls __ieee754_acos; unless the library version is IEEE (-1) or x is a
   NaN, an argument with |x| > 1 builds a DOMAIN exception record, lets matherr see it
   (POSIX mode (2) skips matherr), sets errno = EDOM and returns the record's value (0.0).
   WAITS: no
   entry: x; exit: acos(x) */
double acos(double x)
{
    double z;
    struct exception exc;

    z = __ieee754_acos(x);
    if (_LIB_VERSION == -1 || isnan(x))
        return z;
    if (fabs(x) > 1.0) {
        exc.type = 1;
        exc.name = "acos";
        exc.err = 0;
        exc.arg1 = exc.arg2 = x;
        exc.retval = 0.0;
        if (_LIB_VERSION == 2 || !matherr(&exc))
            errno = 33;
        if (exc.err != 0)
            errno = exc.err;
        return exc.retval;
    } else
        return z;
}

/* @draft 0x11c590 us asin
   NOTE: retail is 328 bytes with one shared errno = EDOM store (two __errno calls in all); ours is
   360 with three call sites, and loads _LIB_VERSION into s4 via lui s4. Source shape not found.
   WHAT IT DOES: C asin: arc sine, with errno = EDOM for |x| > 1.
   HOW: newlib w_asin: as acos, around __ieee754_asin.
   WAITS: no
   entry: x; exit: asin(x) */
double asin(double x)
{
    double z;
    struct exception exc;

    z = __ieee754_asin(x);
    if (_LIB_VERSION == -1 || isnan(x))
        return z;
    if (fabs(x) > 1.0) {
        exc.type = 1;
        exc.name = "asin";
        exc.err = 0;
        exc.arg1 = exc.arg2 = x;
        exc.retval = 0.0;
        if (_LIB_VERSION == 2 || !matherr(&exc))
            errno = 33;
        if (exc.err != 0)
            errno = exc.err;
        return exc.retval;
    } else
        return z;
}
