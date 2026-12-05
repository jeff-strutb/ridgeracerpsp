/* The stream manipulators object file (retail 0x135814 to 0x1358e4): the operators that apply
   a manipulator (setiosflags, resetiosflags, setbase, setw, setprecision) to an output stream.
   The stream reaches its format state through its virtual base: the base's offset is the word
   at -12 of the stream's vtable. The format state holds the precision at +4, the width at +8
   and the format flags at +12. */

/* An output stream: its first word is the vtable pointer. */
struct OutStream {
    int *vptr;
};

/* The format state at the stream's virtual base offset + 4: the precision, the width
   and the flags. */
struct IosFormat {
    int precision;
    int width;
    unsigned int flags;
};

struct SetIosFlags {
    unsigned int f;
};
struct ResetIosFlags {
    unsigned int m;
};
struct SetBase {
    int base;
};
struct SetW {
    int n;
};
struct SetPrecision {
    int n;
};

/* @implements 0x135814 us _ZlsR9OutStream11SetIosFlags
   WHAT IT DOES: Sets the given format flags on the stream (flags |= f); returns the stream.
   HOW: finds the format state through the virtual base offset.
   WAITS: no
   entry: stream, manipulator; exit: the stream */
OutStream &operator<<(OutStream &os, SetIosFlags m)
{
    int o = os.vptr[-3] + 4;
    IosFormat *s = (IosFormat *)((int)&os + o);
    s->flags |= m.f;
    return os;
}

/* @implements 0x135838 us _ZlsR9OutStream13ResetIosFlags
   WHAT IT DOES: Clears the given format flags on the stream (flags &= ~m); returns the stream.
   HOW: finds the format state through the virtual base offset.
   WAITS: no
   entry: stream, manipulator; exit: the stream */
OutStream &operator<<(OutStream &os, ResetIosFlags m)
{
    int o = os.vptr[-3] + 4;
    IosFormat *s = (IosFormat *)((int)&os + o);
    s->flags &= ~m.m;
    return os;
}

/* @implements 0x135860 us _ZlsR9OutStream7SetBase
   WHAT IT DOES: Selects the number base the stream prints integers in: 8 gives the octal
   flag (0x40), 10 decimal (0x02), 16 hex (0x08), any other value no base flag; the base field
   mask 0x4a is cleared first. Returns the stream.
   HOW: finds the format state through the virtual base offset.
   WAITS: no
   entry: stream, manipulator; exit: the stream */
OutStream &operator<<(OutStream &os, SetBase m)
{
    int o = os.vptr[-3] + 4;
    IosFormat *s = (IosFormat *)((int)&os + o);
    unsigned int f = m.base == 8 ? 0x40 : m.base == 10 ? 0x02 : m.base == 16 ? 0x08 : 0;
    s->flags = (s->flags & ~0x4au) | f;
    return os;
}

/* @implements 0x1358b4 us _ZlsR9OutStream12SetPrecision
   WHAT IT DOES: Sets the stream's floating point precision; returns the stream.
   HOW: finds the format state through the virtual base offset.
   WAITS: no
   entry: stream, manipulator; exit: the stream */
OutStream &operator<<(OutStream &os, SetPrecision m)
{
    *(int *)(os.vptr[-3] + (int)&os + 4) = m.n;
    return os;
}

/* @implements 0x1358cc us _ZlsR9OutStream4SetW
   WHAT IT DOES: Sets the stream's field width for the next output; returns the stream.
   HOW: finds the format state through the virtual base offset.
   WAITS: no
   entry: stream, manipulator; exit: the stream */
OutStream &operator<<(OutStream &os, SetW m)
{
    *(int *)(os.vptr[-3] + (int)&os + 8) = m.n;
    return os;
}
