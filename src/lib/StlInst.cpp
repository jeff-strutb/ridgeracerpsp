/* libstdc++ 3.3.3 stl-inst.cc: the explicit instantiations of the pool allocator
   (__default_alloc_template<true, 0>) and std::allocator for char and wchar_t (retail 0x159924
   to 0x159dbc), from the toolchain's <memory> and <bits/stl_alloc.h> with the PSP one-int mutex. */

#define _IN_GCC_LIB
#include "gthr-psp151.h"
#include <memory>

/* @implements 0x1598e4 us _ZNSaIcEC2Ev */
/* @implements 0x1598ec us _ZNSaIcEC1Ev */
/* @implements 0x1598f4 us _ZNSaIcEC2ERKS_ */
/* @implements 0x1598fc us _ZNSaIcEC1ERKS_ */
/* @implements 0x159904 us _ZNSaIcED2Ev */
/* @implements 0x15990c us _ZNSaIcED1Ev */
/* @implements 0x159914 us _ZNKSaIcE7addressERc */
/* @implements 0x15991c us _ZNKSaIcE7addressERKc
   The first six are the empty constructors, copy constructors and destructors of
   allocator<char> (jr ra; nop), the last two return their argument's address. */
/* @implements 0x159924 us _ZNSt24__default_alloc_templateILb1ELi0EE17_S_freelist_indexEj */
/* @implements 0x1599bc us _ZNSt24__default_alloc_templateILb1ELi0EE11_S_round_upEj */
/* @implements 0x1599cc us _ZNSt24__default_alloc_templateILb1ELi0EE8allocateEj */
/* @implements 0x159b18 us _ZNSaIcE8allocateEjPKv */
/* @implements 0x159b70 us _ZNSt24__default_alloc_templateILb1ELi0EE10deallocateEPvj
   Every word matches; the one differing reference is the _Lock destructor call. Retail's four _Lock functions are C2 0x159934, C1 0x159958, D2 0x15997c, D1 0x15999c, and the call goes to D1 (0x15999c); StlAllocLock.cpp tags 0x159934 as C1 and 0x15997c as D1 (they are C2 and D2), so the compiled call resolves to 0x15997c. Exact once those two tags are renamed C2/D2. */
/* @implements 0x159c20 us _ZNSaIcE9constructEPcRKc */
/* @implements 0x159c80 us _ZNKSaIwE8max_sizeEv */
/* @implements 0x159c8c us _ZNSaIwE8allocateEjPKv */
/* @implements 0x159ce4 us _ZNSaIwE10deallocateEPwj */
/* @implements 0x159d08 us _ZNSaIwE9constructEPwRKw */
/* @implements 0x159d28 us _ZNSt24__default_alloc_templateILb1ELi0EE9_S_refillEj */
/* @implements 0x159dbc us _ZNSt24__default_alloc_templateILb1ELi0EE14_S_chunk_allocEjRi */

namespace std {
template class __default_alloc_template<true, 0>;
template class allocator<char>;
template class allocator<wchar_t>;
}
