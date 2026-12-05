/* Printf format string builders of the C++ number formatting library (retail 0x1377f0 to
   0x137964, gap object 386): they turn an ios_base's flags into the "%..." conversion
   string that num_put hands to the C printf family. */

namespace std {

class ios_base {
public:
    void *vptr;
    int precision;
    unsigned flags;
};

class locale {
public:
    class id {
    public:
        id();
    private:
        unsigned _M_index;
    };
};

struct __num_base {
    static void _S_format_float(const ios_base &io, char *fptr, char mod);
    static void _S_format_int(const ios_base &io, char *fptr, char mod, char modl);
};

/* @implements 0x1377f0 us _ZNSt6locale2idC2Ev
   WHAT IT DOES: the constructor of a facet's id object: does nothing (the index is filled in on first use).
   WAITS: no
   entry: this; exit: nothing */
/* @implements 0x1377f8 us _ZNSt6locale2idC1Ev
   WHAT IT DOES: the same constructor (complete object version). */
locale::id::id()
{
}

/* @implements 0x137800 us _ZNSt10__num_base15_S_format_floatERKSt8ios_basePcc
   WHAT IT DOES: writes the printf format for a floating point value, e.g. "%+#.*Lf".
   HOW: '%', then '+' for showpos, '#' for showpoint, ".*" (precision comes as an
   argument), the optional length modifier mod, then f for fixed, e or E for scientific
   (E when uppercase) and g or G otherwise.
   WAITS: no
   entry: io, output buffer, length modifier or 0; exit: buffer holds the NUL ended format */
void __num_base::_S_format_float(const ios_base &io, char *fptr, char mod)
{
    unsigned fl = io.flags;
    *fptr++ = '%';
    if (fl & 0x800)
        *fptr++ = '+';
    if (fl & 0x400)
        *fptr++ = '#';
    *fptr++ = '.';
    *fptr++ = '*';
    if (mod)
        *fptr++ = mod;
    unsigned fld = fl & 0x104;
    if (fld == 4)
        *fptr++ = 'f';
    else if (fld == 0x100)
        *fptr++ = (fl & 0x4000) ? 'E' : 'e';
    else
        *fptr++ = (fl & 0x4000) ? 'G' : 'g';
    *fptr = '\0';
}

/* @implements 0x1378b8 us _ZNSt10__num_base13_S_format_intERKSt8ios_basePccc
   WHAT IT DOES: writes the printf format for an integer, e.g. "%+#lx".
   HOW: '%', '+' for showpos, '#' for showbase, 'l', the optional modifier modl, then
   the conversion: o for octal, x or X for hex (X when uppercase), else mod.
   WAITS: no
   entry: io, output buffer, default conversion, length modifier or 0;
   exit: buffer holds the NUL ended format */
void __num_base::_S_format_int(const ios_base &io, char *fptr, char mod, char modl)
{
    unsigned fl = io.flags;
    *fptr++ = '%';
    if (fl & 0x800)
        *fptr++ = '+';
    if (fl & 0x200)
        *fptr++ = '#';
    *fptr++ = 'l';
    if (modl)
        *fptr++ = modl;
    unsigned base = fl & 0x4a;
    if (base == 8)
        *fptr++ = (fl & 0x4000) ? 'X' : 'x';
    else if (base == 0x40)
        *fptr++ = 'o';
    else
        *fptr++ = mod;
    *fptr = '\0';
}

}
