/* libstdc++ 3.3.3 std::basic_streambuf<char> (retail 0x14c4e8 to 0x14c808, object 392): the
   stream buffer base class. Its vtable is basic_streambuf's (rtti.csv); the linker kept only the
   members the game's stream code uses. Written as the whole-class instantiation through the
   toolchain's own <streambuf>. */

#define _IN_GCC_LIB
#include <streambuf>

/* @implements 0x14c4e8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE4setgEPcS3_S3_
   WHAT IT DOES: basic_streambuf::setg: sets the three get-area pointers (beginning, current, end).
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c528 us _ZNSt15basic_streambufIcSt11char_traitsIcEE15_M_pback_createEv
   WHAT IT DOES: basic_streambuf::_M_pback_create: switches the get area to the one-character putback buffer and remembers the real one.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c5d8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE16_M_pback_destroyEv
   WHAT IT DOES: basic_streambuf::_M_pback_destroy: puts the real get area back after a putback and drops the putback buffer.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c654 us _ZNSt15basic_streambufIcSt11char_traitsIcEE14_M_in_cur_moveEl
   WHAT IT DOES: basic_streambuf::_M_in_cur_move: moves the get pointer by n.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c680 us _ZNSt15basic_streambufIcSt11char_traitsIcEE15_M_out_cur_moveEl
   WHAT IT DOES: basic_streambuf::_M_out_cur_move: moves the put pointer by n.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c6d8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE15_M_out_buf_sizeEv
   WHAT IT DOES: basic_streambuf::_M_out_buf_size: the number of characters in the put area.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c710 us _ZNSt15basic_streambufIcSt11char_traitsIcEED2Ev
   WHAT IT DOES: basic_streambuf destructor (base object): resets the vtable and releases the locale.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c74c us _ZNSt15basic_streambufIcSt11char_traitsIcEED1Ev
   WHAT IT DOES: the same destructor (complete object version).
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c788 us _ZNSt15basic_streambufIcSt11char_traitsIcEED0Ev
   WHAT IT DOES: basic_streambuf deleting destructor.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c7d4 us _ZNKSt15basic_streambufIcSt11char_traitsIcEE6getlocEv
   WHAT IT DOES: basic_streambuf::getloc: copies the buffer's locale.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c800 us _ZNSt15basic_streambufIcSt11char_traitsIcEE5imbueERKSt6locale
   WHAT IT DOES: basic_streambuf::imbue: the default does nothing.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */

namespace std {
template class basic_streambuf<char>;
}
