/* The SGI pool allocator and std::allocator<char>/<wchar_t> as instantiated from libstdc++
   3.3.3's <memory> (retail 0x159934 to 0x15a024). */

#define _IN_GCC_LIB
#include <memory>

namespace std {
template class __default_alloc_template<true, 0>;
template class allocator<char>;
template class allocator<wchar_t>;
}

/* @implements 0x159b10 us _ZNKSaIcE8max_sizeEv
   WHAT IT DOES: allocator<char>::max_size: the largest request (all ones).
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159c38 us _ZNSaIcE7destroyEPc
   WHAT IT DOES: allocator<char>::destroy: nothing to do for a char.
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159c40 us _ZNSaIwEC2Ev
   WHAT IT DOES: allocator<wchar_t> constructor (base object): empty.
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159c48 us _ZNSaIwEC1Ev
   WHAT IT DOES: the same constructor (complete object).
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159c50 us _ZNSaIwEC2ERKS_
   WHAT IT DOES: allocator<wchar_t> copy constructor (base object): empty.
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159c58 us _ZNSaIwEC1ERKS_
   WHAT IT DOES: the same copy constructor (complete object).
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159c60 us _ZNSaIwED2Ev
   WHAT IT DOES: allocator<wchar_t> destructor (base object): empty.
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159c68 us _ZNSaIwED1Ev
   WHAT IT DOES: the same destructor (complete object).
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159c70 us _ZNKSaIwE7addressERw
   WHAT IT DOES: allocator<wchar_t>::address: the address of the reference.
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159c78 us _ZNKSaIwE7addressERKw
   WHAT IT DOES: allocator<wchar_t>::address (const).
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159d20 us _ZNSaIwE7destroyEPw
   WHAT IT DOES: allocator<wchar_t>::destroy: nothing to do.
   HOW: the library template body from the compiler's own <memory>, instantiated whole.
   WAITS: no */

/* @implements 0x159c00 us _ZNSaIcE10deallocateEPcj
   WHAT IT DOES: std::allocator<char>::deallocate(p, n): returns a string block to the pool.
   HOW: calls the pool allocator's deallocate with the pointer and the size.
   WAITS: no
   entry: a0 = this, a1 = pointer, a2 = size; exit: nothing */

/* @implements 0x159f5c us _ZNSt24__default_alloc_templateILb1ELi0EE10reallocateEPvjj
   WHAT IT DOES: pool allocator reallocate(p, old, new): resizes a block.
   HOW: big blocks go to realloc; equal rounded sizes keep the block; otherwise allocate, copy the
   smaller size, deallocate the old block.
   WAITS: no
   entry: a0 = pointer, a1 = old size, a2 = new size; exit: v0 = block */
