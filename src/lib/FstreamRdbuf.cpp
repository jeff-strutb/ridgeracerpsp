/* libstdc++ 3.3.3 std::ofstream and std::fstream (retail 0x156ec0 to 0x158bf8, object 427), the
   file stream classes over basic_filebuf: written as whole-class instantiations through the
   toolchain's own <fstream>, with the library's 4 byte single-thread lock type (see
   FilebufInst.cpp). Only the members that the destructor thunks (FstreamThunks.cpp) and the
   fstream methods (FstreamMethods.cpp) do not already name are tagged here. */

#define _IN_GCC_LIB
#define _GLIBCPP_GCC_GTHR_PSP_H
extern "C" {
int sceKernelCpuSuspendIntr(void);
int sceKernelCpuResumeIntr(int);
}
#include <bits/gthr-single.h>
#include <fstream>

/* @implements 0x157d80 us _ZNKSt14basic_ofstreamIcSt11char_traitsIcEE5rdbufEv
   WHAT IT DOES: ofstream::rdbuf: the address of the stream's own file buffer (this + 4).
   HOW: the library template body from the compiler's own <fstream>, instantiated whole.
   WAITS: no
   entry: a0 = this; exit: v0 = the buffer */
/* @implements 0x1589c8 us _ZNKSt13basic_fstreamIcSt11char_traitsIcEE5rdbufEv
   WHAT IT DOES: fstream::rdbuf: the address of the stream's own file buffer (this + 12).
   HOW: the library template body from the compiler's own <fstream>, instantiated whole.
   WAITS: no
   entry: a0 = this; exit: v0 = the buffer */

namespace std {
template class basic_filebuf<char>;
template class basic_ofstream<char>;
template class basic_fstream<char>;
}
