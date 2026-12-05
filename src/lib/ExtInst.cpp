/* libstdc++ 3.3.3 ext-inst.cc: the explicit instantiation of __gnu_cxx::rope<char> (retail
   0x154eac), from the toolchain's <ext/rope> with the PSP one-int mutex. */

#define _IN_GCC_LIB
#include "gthr-psp151.h"
#include <ext/rope>

/* @implements 0x154eac us _ZN9__gnu_cxx4ropeIcSaIcEE8_S_fetchEPNS_13_Rope_RopeRepIcS1_EEj */

namespace __gnu_cxx {
template class rope<char>;
}
