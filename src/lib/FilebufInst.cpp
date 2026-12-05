/* libstdc++ 3.3.3 std::basic_filebuf<char> (retail 0x15572c to 0x1589c8, object 427): the file
   stream buffer, written as the whole-class instantiation through the toolchain's own <fstream>.
   Members the library fingerprints or the earlier fstream sources already name are tagged there. */

#define _IN_GCC_LIB
/* The library was built with the single-thread mutex type (a 4 byte int), which keeps
   basic_filebuf's lock member at 4 bytes (the _M_file member at +100); the PSP thread header
   of the toolchain has a 16 byte one. */
#define _GLIBCPP_GCC_GTHR_PSP_H
extern "C" {
int sceKernelCpuSuspendIntr(void);
int sceKernelCpuResumeIntr(int);
}
#include <bits/gthr-single.h>
#include <fstream>

/* @implements 0x15572c us _ZNSt13basic_filebufIcSt11char_traitsIcEEC2Ev
   WHAT IT DOES: basic_filebuf constructor (base object): closed file, no buffers, classic locale.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x155854 us _ZNSt13basic_filebufIcSt11char_traitsIcEEC1Ev
   WHAT IT DOES: the same constructor (complete object).
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x15597c us _ZNSt13basic_filebufIcSt11char_traitsIcEED2Ev
   WHAT IT DOES: basic_filebuf destructor (base object): closes the file and frees the buffers.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x155a18 us _ZNSt13basic_filebufIcSt11char_traitsIcEED1Ev
   WHAT IT DOES: the same destructor (complete object).
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x155ab4 us _ZNSt13basic_filebufIcSt11char_traitsIcEED0Ev
   WHAT IT DOES: basic_filebuf deleting destructor.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x155d08 us _ZNSt13basic_filebufIcSt11char_traitsIcEE5closeEv
   WHAT IT DOES: basic_filebuf::close: flushes and closes the file.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x156078 us _ZNSt13basic_filebufIcSt11char_traitsIcEE9pbackfailEi
   WHAT IT DOES: basic_filebuf::pbackfail: puts a character back, re-reading when the get area is at its start.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x156318 us _ZNSt13basic_filebufIcSt11char_traitsIcEE8overflowEi
   WHAT IT DOES: basic_filebuf::overflow: writes the buffered characters and the extra one.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x1563d4 us _ZNSt13basic_filebufIcSt11char_traitsIcEE18_M_really_overflowEi
   WHAT IT DOES: basic_filebuf::_M_really_overflow: converts and writes the put area.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x156568 us _ZNSt13basic_filebufIcSt11char_traitsIcEE22_M_convert_to_externalEPciRiS4_
   WHAT IT DOES: basic_filebuf::_M_convert_to_external: converts internal to external characters through the codecvt facet.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x15686c us _ZNSt13basic_filebufIcSt11char_traitsIcEE7seekoffElSt12_Ios_SeekdirSt13_Ios_Openmode
   WHAT IT DOES: basic_filebuf::seekoff: repositions the file.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x156dd8 us _ZNSt13basic_filebufIcSt11char_traitsIcEE17_M_output_unshiftEv
   WHAT IT DOES: basic_filebuf::_M_output_unshift: does nothing for a stateless conversion.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x156e4c us _ZNSt13basic_filebufIcSt11char_traitsIcEE19_M_is_indeterminateEv
   WHAT IT DOES: basic_filebuf::_M_is_indeterminate: whether the file position needs to be determined.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */

namespace std {
template class basic_filebuf<char>;
}
