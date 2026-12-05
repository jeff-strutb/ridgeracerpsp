/* The <iomanip> manipulators applied to an output stream (retail object 0x14bbb0 to 0x14bc80,
   libstdc++ 3.3.3): the operators that apply setiosflags, resetiosflags, setbase, setprecision
   and setw to a std::ostream, written through the toolchain's own <iomanip>. The stream
   reaches its format state through its virtual base: the base's offset is the word at -12 of
   the stream's vtable. */

#define _IN_GCC_LIB
#include <ostream>
#include <iomanip>

/* @implements 0x14bbb0 us _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St12_Setiosflags
   WHAT IT DOES: os << setiosflags(mask): turns the mask's format flags on.
   HOW: ORs the mask into the flag word of the stream's virtual ios base.
   WAITS: no
   entry: a0 stream, a1 mask; exit: v0 the stream */
/* @implements 0x14bbd4 us _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St14_Resetiosflags
   WHAT IT DOES: os << resetiosflags(mask): turns the mask's format flags off.
   HOW: ANDs the complement of the mask into the flag word.
   WAITS: no
   entry: a0 stream, a1 mask; exit: v0 the stream */
/* @implements 0x14bbfc us _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St8_Setbase
   WHAT IT DOES: os << setbase(n): replaces the base bits (mask 0x4a) of the stream's format flags
   by the bits for the requested base (octal 64, decimal 2, hexadecimal 8, any other base clears
   the field).
   HOW: the ios base is found through the virtual base offset stored before the vtable (-12);
   its flag word is at +8 of that.
   WAITS: no
   entry: a0 stream, a1 base; exit: v0 the stream */
/* @implements 0x14bc50 us _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St13_Setprecision
   WHAT IT DOES: os << setprecision(n): sets the stream's floating point precision.
   WAITS: no
   entry: a0 stream, a1 precision; exit: v0 the stream */
/* @implements 0x14bc68 us _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St5_Setw
   WHAT IT DOES: os << setw(n): sets the stream's field width for the next insertion.
   WAITS: no
   entry: a0 stream, a1 width; exit: v0 the stream */

namespace std {
template ostream &operator<<(ostream &, _Setiosflags);
template ostream &operator<<(ostream &, _Resetiosflags);
template ostream &operator<<(ostream &, _Setbase);
template ostream &operator<<(ostream &, _Setprecision);
template ostream &operator<<(ostream &, _Setw);
}
