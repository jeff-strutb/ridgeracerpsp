/* libstdc++ 3.3.3 __gnu_cxx::stdio_filebuf<char> (retail 0x154f44 to 0x15572c, object 426): the
   stream buffer over a stdio FILE or a descriptor that the standard streams use, written as the
   whole-class instantiation through the toolchain's own <ext/stdio_filebuf.h>. Instantiated on
   its own: the basic_filebuf members it calls are inlined into it, as in retail. */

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
#include <ext/stdio_filebuf.h>

/* @implements 0x154f44 us _ZN9__gnu_cxx13stdio_filebufIcSt11char_traitsIcEEC2EiSt13_Ios_Openmodebj
   WHAT IT DOES: stdio_filebuf constructor from a file descriptor (base object): opens the descriptor in the given mode with the given buffer size.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x1550c8 us _ZN9__gnu_cxx13stdio_filebufIcSt11char_traitsIcEEC1EiSt13_Ios_Openmodebj
   WHAT IT DOES: the same constructor (complete object).
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x15524c us _ZN9__gnu_cxx13stdio_filebufIcSt11char_traitsIcEEC2EP7__sFILESt13_Ios_Openmodej
   WHAT IT DOES: stdio_filebuf constructor from a FILE* (base object): attaches the stdio stream.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x1553c0 us _ZN9__gnu_cxx13stdio_filebufIcSt11char_traitsIcEEC1EP7__sFILESt13_Ios_Openmodej
   WHAT IT DOES: the same constructor (complete object).
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x155534 us _ZN9__gnu_cxx13stdio_filebufIcSt11char_traitsIcEED2Ev
   WHAT IT DOES: stdio_filebuf destructor (base object).
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x1555d0 us _ZN9__gnu_cxx13stdio_filebufIcSt11char_traitsIcEED1Ev
   WHAT IT DOES: the same destructor (complete object).
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */
/* @implements 0x15566c us _ZN9__gnu_cxx13stdio_filebufIcSt11char_traitsIcEED0Ev
   WHAT IT DOES: stdio_filebuf deleting destructor.
   HOW: the library template body from the compiler's own headers, instantiated whole.
   WAITS: no */

namespace __gnu_cxx {
template class stdio_filebuf<char>;
}
