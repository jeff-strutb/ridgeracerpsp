/* libstdc++ 3.3.3 std::basic_streambuf<char> (retail 0x14c4e8 to 0x14d1f0, objects 392 and 393): the
   stream buffer base class. Its vtable is basic_streambuf's (rtti.csv); the linker kept only the
   members the game's stream code uses. Written as the whole-class instantiation through the
   toolchain's own <streambuf>. */

#define _IN_GCC_LIB
#include <streambuf>

/* @draft 0x14c4e8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE4setgEPcS3_S3_ (a copy: placed from src/lib/StreambufMembers.cpp)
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
/* @draft 0x14c654 us _ZNSt15basic_streambufIcSt11char_traitsIcEE14_M_in_cur_moveEl (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::_M_in_cur_move: moves the get pointer by n.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14c680 us _ZNSt15basic_streambufIcSt11char_traitsIcEE15_M_out_cur_moveEl (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::_M_out_cur_move: moves the put pointer by n.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14c6d8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE15_M_out_buf_sizeEv (a copy: placed from src/lib/StreambufMembers.cpp)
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
/* @draft 0x14c788 us _ZNSt15basic_streambufIcSt11char_traitsIcEED0Ev (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf deleting destructor.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14c7d4 us _ZNKSt15basic_streambufIcSt11char_traitsIcEE6getlocEv (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::getloc: copies the buffer's locale.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c800 us _ZNSt15basic_streambufIcSt11char_traitsIcEE5imbueERKSt6locale
   WHAT IT DOES: basic_streambuf::imbue: the default does nothing.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14c808 us _ZNSt15basic_streambufIcSt11char_traitsIcEE8pubimbueERKSt6locale (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::pubimbue: installs a new locale in the buffer and calls imbue.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c88c us _ZNSt15basic_streambufIcSt11char_traitsIcEE6setbufEPci
   WHAT IT DOES: basic_streambuf::setbuf: the default does nothing.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c894 us _ZNSt15basic_streambufIcSt11char_traitsIcEE9pubsetbufEPci
   WHAT IT DOES: basic_streambuf::pubsetbuf: forwards to setbuf.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14c8b8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE7seekoffElSt12_Ios_SeekdirSt13_Ios_Openmode (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::seekoff: the default fails (-1).
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c8e8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE10pubseekoffElSt12_Ios_SeekdirSt13_Ios_Openmode
   WHAT IT DOES: basic_streambuf::pubseekoff: forwards to seekoff.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14c918 us _ZNSt15basic_streambufIcSt11char_traitsIcEE7seekposESt4fposI9mbstate_tESt13_Ios_Openmode (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::seekpos: the default fails (-1).
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14c948 us _ZNSt15basic_streambufIcSt11char_traitsIcEE10pubseekposESt4fposI9mbstate_tESt13_Ios_Openmode (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::pubseekpos: forwards to seekpos.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c9b4 us _ZNSt15basic_streambufIcSt11char_traitsIcEE4syncEv
   WHAT IT DOES: basic_streambuf::sync: the default succeeds (0).
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14c9bc us _ZNSt15basic_streambufIcSt11char_traitsIcEE7pubsyncEv (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::pubsync: forwards to sync.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c9e0 us _ZNKSt15basic_streambufIcSt11char_traitsIcEE4gptrEv
   WHAT IT DOES: basic_streambuf::gptr: the current get pointer.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c9e8 us _ZNKSt15basic_streambufIcSt11char_traitsIcEE5egptrEv
   WHAT IT DOES: basic_streambuf::egptr: the end of the get area.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14c9f0 us _ZNSt15basic_streambufIcSt11char_traitsIcEE9showmanycEv
   WHAT IT DOES: basic_streambuf::showmanyc: the default says 0 characters are known to be available.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14c9f8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE8in_availEv (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::in_avail: characters left in the get area, else showmanyc().
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14ca64 us _ZNSt15basic_streambufIcSt11char_traitsIcEE9underflowEv
   WHAT IT DOES: basic_streambuf::underflow: the default reports end of file.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14ca6c us _ZNSt15basic_streambufIcSt11char_traitsIcEE5sgetcEv (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::sgetc: the next character without consuming it.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14cab8 us _ZNSt15basic_streambufIcSt11char_traitsIcEE6snextcEv (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::snextc: advances one character and returns the next.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14cb00 us _ZNSt15basic_streambufIcSt11char_traitsIcEE5uflowEv
   WHAT IT DOES: basic_streambuf::uflow: underflow, then advance.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14cb9c us _ZNSt15basic_streambufIcSt11char_traitsIcEE6sbumpcEv (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::sbumpc: the next character, consuming it.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14cc10 us _ZNSt15basic_streambufIcSt11char_traitsIcEE5sgetnEPci
   WHAT IT DOES: basic_streambuf::sgetn: forwards to xsgetn.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14cc34 us _ZNSt15basic_streambufIcSt11char_traitsIcEE9pbackfailEi
   WHAT IT DOES: basic_streambuf::pbackfail: the default reports failure.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14cc3c us _ZNSt15basic_streambufIcSt11char_traitsIcEE9sputbackcEc (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::sputbackc: puts a character back into the get area.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14ccc4 us _ZNSt15basic_streambufIcSt11char_traitsIcEE7sungetcEv
   WHAT IT DOES: basic_streambuf::sungetc: moves the get pointer back one.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14cd34 us _ZNSt15basic_streambufIcSt11char_traitsIcEE8overflowEi
   WHAT IT DOES: basic_streambuf::overflow: the default reports failure.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14cd3c us _ZNSt15basic_streambufIcSt11char_traitsIcEE5sputcEc (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::sputc: stores a character at the put pointer, else overflow.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14cda0 us _ZNSt15basic_streambufIcSt11char_traitsIcEE5sputnEPKci (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::sputn: forwards to xsputn.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14cdc4 us _ZNSt15basic_streambufIcSt11char_traitsIcEEC2Ev
   WHAT IT DOES: basic_streambuf::constructor (base object): empty buffer, classic locale.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14ce54 us _ZNSt15basic_streambufIcSt11char_traitsIcEEC1Ev
   WHAT IT DOES: basic_streambuf::constructor (complete object).
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14cee4 us _ZNKSt15basic_streambufIcSt11char_traitsIcEE5ebackEv
   WHAT IT DOES: basic_streambuf::eback: the start of the get area.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14ceec us _ZNSt15basic_streambufIcSt11char_traitsIcEE5gbumpEi (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::gbump: moves the get pointer.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14cefc us _ZNKSt15basic_streambufIcSt11char_traitsIcEE5pbaseEv
   WHAT IT DOES: basic_streambuf::pbase: the start of the put area.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14cf04 us _ZNKSt15basic_streambufIcSt11char_traitsIcEE4pptrEv
   WHAT IT DOES: basic_streambuf::pptr: the put pointer.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14cf0c us _ZNKSt15basic_streambufIcSt11char_traitsIcEE5epptrEv
   WHAT IT DOES: basic_streambuf::epptr: the end of the put area.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14cf14 us _ZNSt15basic_streambufIcSt11char_traitsIcEE5pbumpEi (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::pbump: moves the put pointer.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @draft 0x14cf24 us _ZNSt15basic_streambufIcSt11char_traitsIcEE4setpEPcS3_ (a copy: placed from src/lib/StreambufMembers.cpp)
   WHAT IT DOES: basic_streambuf::setp: sets the put area.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14cf60 us _ZNSt15basic_streambufIcSt11char_traitsIcEE6xsgetnEPci
   WHAT IT DOES: basic_streambuf::xsgetn: reads up to n characters.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14d060 us _ZNSt15basic_streambufIcSt11char_traitsIcEE6xsputnEPKci
   WHAT IT DOES: basic_streambuf::xsputn: writes up to n characters.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14d140 us _ZNSt15basic_streambufIcSt11char_traitsIcEEC2ERKS2_
   WHAT IT DOES: basic_streambuf::copy constructor (base object).
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14d194 us _ZNSt15basic_streambufIcSt11char_traitsIcEEC1ERKS2_
   WHAT IT DOES: basic_streambuf::copy constructor (complete object).
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */
/* @implements 0x14d1e8 us _ZNSt15basic_streambufIcSt11char_traitsIcEEaSERKS2_
   WHAT IT DOES: basic_streambuf::copy assignment.
   HOW: the library template body from the compiler's own <streambuf>, instantiated for char.
   WAITS: no */

namespace std {
template class basic_streambuf<char>;
}
