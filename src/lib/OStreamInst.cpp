/* Members of std::ostream (the char instantiation of basic_ostream) that the game's iostream
   use pulled in from libstdc++ 3.3.3's headers (retail 0x1499d8 to 0x14bbb0, object 389): the
   virtual destructor thunks, the manipulator inserters, the sentry and the character insertion
   helpers. The bodies come straight from the compiler's own <ostream>; each member below is
   the retail copy of one instantiation. The numeric inserters, constructors and destructors of
   the same instantiation are tagged where the library fingerprints name them. */

#define _IN_GCC_LIB
#include <ostream>
#include <iomanip>

/* @draft 0x149af8 us _ZTv0_n12_NSoD1Ev (a copy: placed from src/lib/OstreamMembers.cpp)
   WHAT IT DOES: virtual thunk for the complete destructor of ostream.
   HOW: adds the virtual base offset (from the vtable at -12) to this and runs ~ostream (complete).
   WAITS: no
   entry: a0 = pointer to the basic_ios base */
/* @draft 0x149b64 us _ZTv0_n12_NSoD0Ev (a copy: placed from src/lib/OstreamMembers.cpp)
   WHAT IT DOES: virtual thunk for the deleting destructor of ostream.
   HOW: adds the virtual base offset to this and runs the deleting ~ostream.
   WAITS: no
   entry: a0 = pointer to the basic_ios base */
/* @draft 0x149b88 us _ZNSolsEPFRSoS_E (a copy: placed from src/lib/OstreamMembers.cpp)
   WHAT IT DOES: operator<<(ostream& (*)(ostream&)): the stream-manipulator inserter, `cout << endl`.
   HOW: calls the manipulator with *this and returns what it returns.
   WAITS: no
   entry: a0 = this, a1 = manipulator; exit: v0 = manipulator result */
/* @draft 0x149ba4 us _ZNSolsEPFRSt9basic_iosIcSt11char_traitsIcEES3_E (a copy: placed from src/lib/OstreamMembers.cpp)
   WHAT IT DOES: operator<<(basic_ios& (*)(basic_ios&)): manipulator on the virtual basic_ios base.
   HOW: adjusts this by the virtual base offset, calls the manipulator, returns *this.
   WAITS: no
   entry: a0 = this, a1 = manipulator; exit: v0 = this */
/* @draft 0x149bd8 us _ZNSolsEPFRSt8ios_baseS0_E (a copy: placed from src/lib/OstreamMembers.cpp)
   WHAT IT DOES: operator<<(ios_base& (*)(ios_base&)): manipulator on the ios_base part (+4 inside the basic_ios base).
   HOW: adjusts this to its ios_base, calls the manipulator, returns *this.
   WAITS: no
   entry: a0 = this, a1 = manipulator; exit: v0 = this */
/* @draft 0x149c10 us _ZNSo6sentryD2Ev (a copy: placed from src/lib/OstreamMembers.cpp)
   WHAT IT DOES: ostream::sentry destructor: when unit buffering is on and no exception is
   in flight, flushes the stream buffer; a failed flush sets badbit.
   WAITS: no
   entry: a0 = this */
/* @draft 0x149cb8 us _ZNSo6sentryD1Ev (a copy: placed from src/lib/OstreamMembers.cpp)
   WHAT IT DOES: the same destructor (complete object version). */
/* @draft 0x149d60 us _ZNSo6sentrycvbEv (a copy: placed from src/lib/OstreamMembers.cpp)
   WHAT IT DOES: ostream::sentry::operator bool: tells whether the sentry may write.
   HOW: returns the _M_ok byte at +0.
   WAITS: no
   entry: a0 = this; exit: v0 = ok */
/* @draft 0x14b5a8 us _ZNSo6sentryC2ERSo (a copy: placed from src/lib/OstreamMembers.cpp)
   WHAT IT DOES: ostream::sentry constructor: ties and flushes the tied stream, checks the stream is good.
   WAITS: no
   entry: a0 = this, a1 = stream */
/* @draft 0x14b644 us _ZNSo6sentryC1ERSo (a copy: placed from src/lib/OstreamMembers.cpp)
   WHAT IT DOES: the same constructor (complete object version). */
/* @implements 0x14b918 us _ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_a
   WHAT IT DOES: operator<<(ostream&, signed char): inserts the character.
   HOW: forwards to operator<<(ostream&, char).
   WAITS: no
   entry: a0 = stream, a1 = character; exit: v0 = stream */
/* @implements 0x14bb20 us _ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_PKa
   WHAT IT DOES: operator<<(ostream&, signed char const*): inserts the string.
   HOW: forwards to operator<<(ostream&, char const*).
   WAITS: no
   entry: a0 = stream, a1 = string; exit: v0 = stream */
/* @implements 0x14bb3c us _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St8_SetfillIS3_E
   WHAT IT DOES: operator<<(ostream&, _Setfill<char>): the setfill manipulator on an output stream.
   HOW: sets the fill character of the stream (widening the default blank first when it was never set).
   WAITS: no
   entry: a0 = stream, a1 = fill character; exit: v0 = stream */

namespace std {
template class basic_ostream<char>;
template ostream &operator<<(ostream &, unsigned char);
template ostream &operator<<(ostream &, signed char);
template ostream &operator<<(ostream &, const unsigned char *);
template ostream &operator<<(ostream &, const signed char *);
template ostream &operator<<(ostream &, _Setfill<char>);
}
