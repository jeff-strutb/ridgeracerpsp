/* Inline members of std::istream (the char instantiation of basic_istream) that the game's
   iostream use pulled in from libstdc++ 3.3.3's headers (retail 0x13253c to 0x135814): the
   virtual destructor thunks, the manipulator and character extractors, get/getline/ignore/
   readsome, the sentry and the ws/setfill helpers. The library bodies come straight from the
   compiler's own <istream>; each member below is the retail copy of one instantiation. */

#define _IN_GCC_LIB
#include <istream>
#include <iomanip>

/* @implements 0x132678 us _ZTv0_n12_NSiD1Ev
   WHAT IT DOES: virtual thunk for the complete destructor of istream.
   HOW: adds the virtual base offset (from the vtable at -12) to this and runs ~istream (complete).
   WAITS: no
   entry: a0 = pointer to the basic_ios base */
/* @implements 0x1326e8 us _ZTv0_n12_NSiD0Ev
   WHAT IT DOES: virtual thunk for the deleting destructor of istream.
   HOW: adds the virtual base offset to this and runs the deleting ~istream.
   WAITS: no
   entry: a0 = pointer to the basic_ios base */
/* @implements 0x13270c us _ZNSirsEPFRSiS_E
   WHAT IT DOES: operator>>(istream& (*)(istream&)): the stream-manipulator extractor, `cin >> ws`.
   HOW: calls the manipulator with *this and returns what it returns.
   WAITS: no
   entry: a0 = this, a1 = manipulator; exit: v0 = manipulator result */
/* @implements 0x132728 us _ZNSirsEPFRSt9basic_iosIcSt11char_traitsIcEES3_E
   WHAT IT DOES: operator>>(basic_ios& (*)(basic_ios&)): manipulator on the virtual basic_ios base.
   HOW: adjusts this by the virtual base offset, calls the manipulator, returns *this.
   WAITS: no
   entry: a0 = this, a1 = manipulator; exit: v0 = this */
/* @implements 0x13275c us _ZNSirsEPFRSt8ios_baseS0_E
   WHAT IT DOES: operator>>(ios_base& (*)(ios_base&)): manipulator on the ios_base part (+4 inside the basic_ios base).
   HOW: adjusts this to its ios_base, calls the manipulator, returns *this.
   WAITS: no
   entry: a0 = this, a1 = manipulator; exit: v0 = this */
/* @implements 0x132794 us _ZNSi6sentrycvbEv
   WHAT IT DOES: istream::sentry::operator bool: tells whether the sentry may read.
   HOW: returns the _M_ok byte at +0.
   WAITS: no
   entry: a0 = this; exit: v0 = ok */
/* @implements 0x1339f8 us _ZNKSi6gcountEv
   WHAT IT DOES: istream::gcount(): the number of characters the last unformatted input read.
   HOW: returns _M_gcount at +4.
   WAITS: no
   entry: a0 = this; exit: v0 = count */
/* @implements 0x133a00 us _ZNSi3getEv
   WHAT IT DOES: istream::get(): reads one character and returns it as an int.
   HOW: builds a sentry, takes the next character from the stream buffer with sbumpc and sets eofbit/failbit on end.
   WAITS: no
   entry: a0 = this; exit: v0 = character or EOF */
/* @implements 0x133b0c us _ZNSi3getERc
   WHAT IT DOES: istream::get(char&): reads one character into the argument.
   HOW: sentry, then sbumpc; stores the character on success, sets failbit on end.
   WAITS: no
   entry: a0 = this, a1 = char reference; exit: v0 = this */
/* @implements 0x133c1c us _ZNSi3getEPcic
   WHAT IT DOES: istream::get(char*, streamsize, char): reads a line up to the delimiter without consuming it.
   HOW: sentry, then sbumpc/sgetc loop until n-1 characters or the delimiter, then writes the NUL.
   WAITS: no
   entry: a0 = this, a1 = buffer, a2 = n, a3 = delimiter; exit: v0 = this */
/* @implements 0x133df8 us _ZNSi3getEPci
   WHAT IT DOES: istream::get(char*, streamsize): get with the newline delimiter.
   HOW: widens '\n' through the stream's ctype and calls the three argument get.
   WAITS: no
   entry: a0 = this, a1 = buffer, a2 = n; exit: v0 = this */
/* @implements 0x133e58 us _ZNSi3getERSt15basic_streambufIcSt11char_traitsIcEEc
   WHAT IT DOES: istream::get(streambuf&, char): copies characters into a stream buffer up to the delimiter.
   HOW: sentry, then sbumpc and sputc until the delimiter, an error or the end.
   WAITS: no
   entry: a0 = this, a1 = stream buffer, a2 = delimiter; exit: v0 = this */
/* @implements 0x13407c us _ZNSi7getlineEPcic
   WHAT IT DOES: istream::getline(char*, streamsize, char): reads a line and consumes the delimiter.
   HOW: sentry, then reads characters until the delimiter or n-1, writes the NUL.
   WAITS: no
   entry: a0 = this, a1 = buffer, a2 = n, a3 = delimiter; exit: v0 = this */
/* @implements 0x134284 us _ZNSi7getlineEPci
   WHAT IT DOES: istream::getline(char*, streamsize): getline with the newline delimiter.
   HOW: widens '\n' and calls the three argument getline.
   WAITS: no
   entry: a0 = this, a1 = buffer, a2 = n; exit: v0 = this */
/* @implements 0x1342e4 us _ZNSi6ignoreEii
   WHAT IT DOES: istream::ignore(streamsize, int_type): discards characters up to a count or a delimiter.
   HOW: sentry, then sbumpc until n characters, the delimiter or the end.
   WAITS: no
   entry: a0 = this, a1 = n, a2 = delimiter; exit: v0 = this */
/* @implements 0x134688 us _ZNSi8readsomeEPci
   WHAT IT DOES: istream::readsome(char*, streamsize): reads what is already buffered.
   HOW: sentry, asks the stream buffer how many characters are available (showmanyc) and reads that many.
   WAITS: no
   entry: a0 = this, a1 = buffer, a2 = n; exit: v0 = count read */
/* @implements 0x134eec us _ZNSi6sentryC2ERSib
   WHAT IT DOES: istream::sentry constructor (base-object form): flushes the tied stream, skips white space and checks the state.
   HOW: flush the tie(), then if skipws is set skip blanks with sbumpc, setting failbit/eofbit as needed.
   WAITS: no
   entry: a0 = this, a1 = istream, a2 = noskipws */
/* @implements 0x1350d4 us _ZNSi6sentryC1ERSib
   WHAT IT DOES: istream::sentry constructor (complete-object form): identical body to the one above.
   HOW: as above.
   WAITS: no
   entry: a0 = this, a1 = istream, a2 = noskipws */
/* @implements 0x1354e4 us _ZStrsISt11char_traitsIcEERSt13basic_istreamIcT_ES5_Rh
   WHAT IT DOES: operator>>(istream&, unsigned char&).
   HOW: forwards to the char& extractor.
   WAITS: no
   entry: a0 = stream, a1 = reference; exit: v0 = stream */
/* @implements 0x135500 us _ZStrsISt11char_traitsIcEERSt13basic_istreamIcT_ES5_Ra
   WHAT IT DOES: operator>>(istream&, signed char&).
   HOW: forwards to the char& extractor.
   WAITS: no
   entry: a0 = stream, a1 = reference; exit: v0 = stream */
/* @implements 0x13551c us _ZStrsIcSt11char_traitsIcEERSt13basic_istreamIT_T0_ES6_PS3_
   WHAT IT DOES: operator>>(istream&, char*): reads one blank-delimited word into a buffer.
   HOW: sentry, then sbumpc into the buffer until white space, honouring width(), writes the NUL.
   WAITS: no
   entry: a0 = stream, a1 = buffer; exit: v0 = stream */
/* @implements 0x135768 us _ZStrsISt11char_traitsIcEERSt13basic_istreamIcT_ES5_Ph
   WHAT IT DOES: operator>>(istream&, unsigned char*).
   HOW: forwards to the char* extractor.
   WAITS: no
   entry: a0 = stream, a1 = buffer; exit: v0 = stream */
/* @implements 0x135784 us _ZStrsISt11char_traitsIcEERSt13basic_istreamIcT_ES5_Pa
   WHAT IT DOES: operator>>(istream&, signed char*).
   HOW: forwards to the char* extractor.
   WAITS: no
   entry: a0 = stream, a1 = buffer; exit: v0 = stream */
/* @implements 0x1357a0 us _ZStrsIcSt11char_traitsIcEERSt13basic_istreamIT_T0_ES6_St8_SetfillIS3_E
   WHAT IT DOES: operator>>(istream&, _Setfill<char>): the setfill manipulator on an input stream.
   HOW: sets the fill character of the stream (widening the default blank first when it was never set).
   WAITS: no
   entry: a0 = stream, a1 = fill character; exit: v0 = stream */

namespace std {
template class basic_istream<char>;
template istream &operator>>(istream &, char *);
template istream &ws(istream &);
template istream &operator>>(istream &, _Setfill<char>);
template istream &operator>>(istream &, char &);
template istream &operator>>(istream &, unsigned char &);
template istream &operator>>(istream &, signed char &);
template istream &operator>>(istream &, unsigned char *);
template istream &operator>>(istream &, signed char *);
}
