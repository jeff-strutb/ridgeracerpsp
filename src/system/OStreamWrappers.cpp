/* Small libstdc++ std::ostream wrappers (retail 0x14a490, 0x14b728, 0x14b744, 0x14b8fc,
   0x14bb04; object 389). The standard headers need the PSP SDK, so the few members used are
   declared here with the names libstdc++ mangles them to (std::basic_ostream<char>). */

namespace std {

template <class C>
struct char_traits;
template <>
struct char_traits<char> {
};

template <class C, class T>
struct basic_ostream {
    basic_ostream &operator<<(unsigned long n);
    /* @implements 0x14a490 us _ZNSolsEj
       WHAT IT DOES: ostream::operator<<(unsigned int): inserts the number as an unsigned long.
       HOW: forwards to operator<<(unsigned long).
       WAITS: no
       entry: a0 stream, a1 value; exit: v0 the stream */
    basic_ostream &operator<<(unsigned int n) { return *this << (unsigned long)n; }
    basic_ostream &put(char c);
    basic_ostream &flush();
};

typedef basic_ostream<char, char_traits<char> > ostream;

/* @implements 0x14b728 us _ZSt4endsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_
   WHAT IT DOES: std::ends(ostream&): writes a NUL character to the stream.
   HOW: os.put(char()).
   WAITS: no
   entry: a0 stream; exit: v0 the stream */
template <class C, class T>
basic_ostream<C, T> &ends(basic_ostream<C, T> &os)
{
    return os.put(C());
}

/* @implements 0x14b744 us _ZSt5flushIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_
   WHAT IT DOES: std::flush(ostream&): flushes the stream.
   HOW: os.flush().
   WAITS: no
   entry: a0 stream; exit: v0 the stream */
template <class C, class T>
basic_ostream<C, T> &flush(basic_ostream<C, T> &os)
{
    return os.flush();
}

template <class T>
basic_ostream<char, T> &operator<<(basic_ostream<char, T> &os, char c);
template <class T>
basic_ostream<char, T> &operator<<(basic_ostream<char, T> &os, const char *s);

/* @implements 0x14b8fc us _ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_h
   WHAT IT DOES: operator<<(ostream&, unsigned char): inserts the byte as a char.
   HOW: sign-extends the byte to char and calls the char overload.
   WAITS: no
   entry: a0 stream, a1 byte; exit: v0 the stream */
template <class T>
basic_ostream<char, T> &operator<<(basic_ostream<char, T> &os, unsigned char c)
{
    return os << (char)c;
}

/* @implements 0x14bb04 us _ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_PKh
   WHAT IT DOES: operator<<(ostream&, const unsigned char*): inserts the string as a const char*.
   HOW: reinterprets the pointer and calls the const char* overload.
   WAITS: no
   entry: a0 stream, a1 string; exit: v0 the stream */
template <class T>
basic_ostream<char, T> &operator<<(basic_ostream<char, T> &os, const unsigned char *s)
{
    return os << (const char *)s;
}

template ostream &ends(ostream &);
template ostream &flush(ostream &);
template ostream &operator<<(ostream &, unsigned char);
template ostream &operator<<(ostream &, const unsigned char *);
template struct basic_ostream<char, char_traits<char> >;

}
